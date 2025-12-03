// Copyright Epic Games, Inc. All Rights Reserved.

#include "Variant_Shooter/ShooterPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "ShooterCharacter.h"
#include "ShooterBulletCounterUI.h"
#include "Multi.h"
#include "ShooterBPLibrary.h"
#include "EnhancedInputComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "EngineUtils.h"
#include "MultiSaveGame.h"
#include "MultiSaveSystem.h"
#include "TagActor.h"
#include "Widgets/Input/SVirtualJoystick.h"

void AShooterPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController())
	{
		// create the bullet counter widget and add it to the screen
		BulletCounterUI = CreateWidget<UShooterBulletCounterUI>(this, BulletCounterUIClass);

		if (BulletCounterUI)
		{
			UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(this);
			BulletCounterUI->AddToPlayerScreen(0);
			BulletCounterUI->SetOwningPlayer(this);
		} else {

			UE_LOG(LogMulti, Error, TEXT("Could not spawn bullet counter widget."));

		}
		
	}
	if (UMultiSaveSystem* MSS = GetGameInstance()->GetSubsystem<UMultiSaveSystem>())
	{
		MSS->OnAsyncSaveDone.AddDynamic(this, &AShooterPlayerController::HandleSaveDone);
	}
}

void AShooterPlayerController::HandleSaveDone()
{
	if (!BulletCounterUI) return;

	BulletCounterUI->CircularThrobber->SetVisibility(ESlateVisibility::Visible);

	FTimerHandle Timer;
	GetWorld()->GetTimerManager().SetTimer(Timer, [this]()
	{
		if (BulletCounterUI)
		{
			BulletCounterUI->CircularThrobber->SetVisibility(ESlateVisibility::Hidden);
		}
	}, 0.25f, false);
}

void AShooterPlayerController::SetupInputComponent()
{
	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// add the input mapping contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
				
			}

			// only add these IMCs if we're not using mobile touch input
			if (!SVirtualJoystick::ShouldDisplayTouchInterface())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
					
				}
			}
		}

	}
}

void AShooterPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ClientOnPossess();
	AShooterPlayerState* PS = InPawn->GetPlayerState<AShooterPlayerState>();
	if (!PS) return;

	// Get the team value from the player state
	EShooterTeam PlayerTeam = PS->Team;

	// Tell the pawn which team it's on
	if (AShooterCharacter* Char = Cast<AShooterCharacter>(InPawn))
	{
		Char->SetTeam(PlayerTeam);
	}
	if (GetNetMode() == NM_ListenServer)
	{
		SetupDelegates();
	}
}

void AShooterPlayerController::OnPawnDestroyed(AActor* DestroyedActor)
{
	// reset the bullet counter HUD
	BulletCounterUI->BP_UpdateBulletCounter(0, 0);
}

void AShooterPlayerController::OnBulletCountUpdated(int32 MagazineSize, int32 Bullets)
{
	// update the UI
	if (BulletCounterUI)
	{
		BulletCounterUI->BP_UpdateBulletCounter(MagazineSize, Bullets);
	}
}

void AShooterPlayerController::OnPawnDamaged(float LifePercent)
{
	if (IsValid(BulletCounterUI))
	{
		BulletCounterUI->BP_Damaged(LifePercent);
	}
}

void AShooterPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();

		SetupDelegates();
	

}

void AShooterPlayerController::Alert(const FString& Text, FLinearColor Color, float Duration)
{
	BulletCounterUI->ShowAlert(Text, Color,Duration);
}

void AShooterPlayerController::SetupDelegates()
{
	// Only mess with the delegates on the local controller (since they're for the UI)
	if (GetPawn() && IsLocalPlayerController())
	{
		// subscribe to the pawn's OnDestroyed delegate
		GetPawn()->OnDestroyed.AddUniqueDynamic(this, &AShooterPlayerController::OnPawnDestroyed);

		// is this a shooter character?
		if (AShooterCharacter* ShooterCharacter = GetPawn<AShooterCharacter>())
		{
			ShooterCharacter->OnBulletCountUpdated.AddUniqueDynamic(this, &AShooterPlayerController::OnBulletCountUpdated);
			ShooterCharacter->OnDamaged.AddUniqueDynamic(this, &AShooterPlayerController::OnPawnDamaged);

			// force update the life bar
			ShooterCharacter->OnDamaged.Broadcast(1.0f);
		}
	}
}

void AShooterPlayerController::SelectTagIndex(int32 Index)
{
	CurrentIndex = Index;

	if (BulletCounterUI)
	{
		BulletCounterUI->UpdateTagDisplay(Index);
	}
}

void AShooterPlayerController::ServerApplyTag_Implementation(int32 index)
{
	if (!TagActorClasses.IsValidIndex(index))
		return;
	AShooterCharacter* Char = GetPawn<AShooterCharacter>();
	if (Char)
	{
		// We need to ignore all the shooter characters in the world
		FCollisionQueryParams CollisionParams;
		for (TActorIterator<AShooterCharacter> Iter(GetWorld()); Iter; ++Iter)
		{
			CollisionParams.AddIgnoredActor(*Iter);
		}

		// Do a line trace 500 units (5m) in the direction we're facing
		FHitResult HitResult;
		FVector StartPoint = Char->GetActorLocation();
		FVector EndPoint = StartPoint + ControlRotation.Vector() * 500.0f;
		GetWorld()->LineTraceSingleByChannel(HitResult, StartPoint, EndPoint, ECC_Camera, CollisionParams);
		UMultiSaveSystem* SaveSystem = GetGameInstance()->GetSubsystem<UMultiSaveSystem>();
		if (!SaveSystem) return;
		UMultiSaveGame* SaveGame = SaveSystem->MultiSaveGame;
		if (HitResult.bBlockingHit)
		{
			// Setup spawn parameters to always spawn the tag actor, even if colliding
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			// Spawn at the hit location with specified rotation
			FRotator SpawnRotation = FRotator::ZeroRotator;
			ATagActor* TagActor = GetWorld()->SpawnActor<ATagActor>(TagActorClasses[index], HitResult.Location, SpawnRotation, SpawnParameters);
			if (TagActor)
			{

				FQuat Quaternion;
				
				float Dot = FVector::DotProduct(FVector::XAxisVector, -HitResult.Normal);
				// Handle collinear case where initial and desired facing are the same (no rotation)
				if (Dot == 1.0f)
				{
					Quaternion = FQuat::Identity;
				}
				// Handle collinear case where we have to yaw 180 degrees
				else if (Dot == -1.0f)
				{
					Quaternion = FQuat(FVector::ZAxisVector, UE_PI);
				}
				else
				{
					// Axis of rotation is initial facing (unit x) cross desired facing
					FVector Axis = FVector::CrossProduct(FVector::XAxisVector, -HitResult.Normal);
					Axis.Normalize();
					float Angle = FMath::Acos(Dot);
					Quaternion = FQuat(Axis, Angle);
				}
				SpawnRotation = FRotator(Quaternion);
				// If we're on the ground/ceiling, yaw based on player control yaw
				// Use nearly zero with an error tolerance of 0.1 (default tolerance is too strict)
				if (!FMath::IsNearlyZero(SpawnRotation.Pitch, 0.1f))
				{
					SpawnRotation.Yaw = ControlRotation.Yaw + 90.0f;
				}
				// Otherwise, apply the 90 degrees of roll
				else
				{
					SpawnRotation.Roll += 90.0f;
				}

				TagActor->SetActorRotation(SpawnRotation);
				FTagActorSaveData SaveData;
				FVector Scale = TagActor->GetActorScale3D();
				SaveData.Transform = FTransform(SpawnRotation, HitResult.Location, Scale);

				SaveData.ClassType = TagActor->GetClass();
				SaveGame->TagActors.Add(SaveData);
			}
		}
	}
}

void AShooterPlayerController::ClientOnPossess_Implementation()
{
	UWidgetBlueprintLibrary::SetInputMode_GameOnly(this);
}


