// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/ShooterGameMode.h"
#include "ShooterGameState.h"
#include "ShooterPlayerController.h"
#include "ShooterUI.h"
#include "StateTreeTypes.h"
#include "Engine/PlayerStartPIE.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MeshPaintVisualize.h"
#include "MultiSaveSystem.h"
#include "ShooterCharacter.h"

AShooterGameMode::AShooterGameMode()
{
	PlayerStateClass = AShooterPlayerState::StaticClass();
	GameStateClass = AShooterGameState::StaticClass();
	bDelayedStart = true;
}

void AShooterGameMode::BeginPlay()
{
	Super::BeginPlay();
}

void AShooterGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	SaveGame(false);
}

void AShooterGameMode::HandleMatchHasStarted()
{
	Super::HandleMatchHasStarted();
	FTimerDelegate SaveDelegate;
	SaveDelegate.BindUObject(this, &AShooterGameMode::SaveGame, true);
	GetWorld()->GetTimerManager().SetTimer(
		SaveTimer,
		SaveDelegate,
		5.0f,
		true
	);
}

void AShooterGameMode::SaveGame(bool bAsync)
{
	if (UMultiSaveSystem* MSS = GetGameInstance()->GetSubsystem<UMultiSaveSystem>())
	{
		MSS->SaveGroundTruthToSlot(bAsync);
	}
}

void AShooterGameMode::IncrementTeamScore(uint8 TeamByte)
{
	// retrieve the team score if any
	int32 Score = 0;
	if (int32* FoundScore = TeamScores.Find(TeamByte))
	{
		Score = *FoundScore;
	}

	// increment the score for the given team
	++Score;
	TeamScores.Add(TeamByte, Score);
}

void AShooterGameMode::GenericPlayerInitialization(AController* C)
{
	Super::GenericPlayerInitialization(C);

	// Make sure the controller is valid
	if (!C) return;

	// Retrieve the player's state (using the templated helper)
	AShooterPlayerState* PS = C->GetPlayerState<AShooterPlayerState>();
	if (!PS) return;

	// If this player already has a team, do nothing
	if (PS->Team != EShooterTeam::None) 
		return;

	// Count current players per team
	int32 RedCount  = 0;
	int32 BlueCount = 0;

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC) continue;

		if (AShooterPlayerState* OtherPS = PC->GetPlayerState<AShooterPlayerState>())
		{
			if (OtherPS->Team == EShooterTeam::Red)      RedCount++;
			else if (OtherPS->Team == EShooterTeam::Blue) BlueCount++;
		}
	}

	PS->Team = (RedCount <= BlueCount) ? EShooterTeam::Red : EShooterTeam::Blue;
}

bool AShooterGameMode::ShouldSpawnAtStartSpot(AController* Player)
{
	return false;
}

AActor* AShooterGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	APlayerStart* FoundPlayerStart = nullptr;
	UClass* PawnClass = GetDefaultPawnClassForController(Player);
	APawn* PawnToFit = PawnClass ? PawnClass->GetDefaultObject<APawn>() : nullptr;
	TArray<APlayerStart*> UnOccupiedStartPoints;
	TArray<APlayerStart*> OccupiedStartPoints;
	TArray<APlayerStart*> BackUpStartPoints;
	UWorld* World = GetWorld();

	// NEW!!!! Figure out the player's team
	EShooterTeam Team = Player->GetPlayerState<AShooterPlayerState>()->Team;

	// NEW!!!! Assign start tag based on team
	FName PlayerStartTag = NAME_None;
	switch (Team)
	{
	case EShooterTeam::None:
		PlayerStartTag = "Backup";
		break;
	case EShooterTeam::Red:
		PlayerStartTag = "Red";
		break;
	case EShooterTeam::Blue:
		PlayerStartTag = "Blue";
		break;
	}
	
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		APlayerStart* PlayerStart = *It;

		if (PlayerStart->IsA<APlayerStartPIE>())
		{
			// Always prefer the first "Play from Here" PlayerStart, if we find one while in PIE mode
			FoundPlayerStart = PlayerStart;
			break;
		}
		// NEW!!!! Prioritize player starts which match the team
		else if (PlayerStartTag == NAME_None || PlayerStartTag == PlayerStart->PlayerStartTag)
		{
			FVector ActorLocation = PlayerStart->GetActorLocation();
			const FRotator ActorRotation = PlayerStart->GetActorRotation();
			if (!World->EncroachingBlockingGeometry(PawnToFit, ActorLocation, ActorRotation))
			{
				UnOccupiedStartPoints.Add(PlayerStart);
			}
			else if (World->FindTeleportSpot(PawnToFit, ActorLocation, ActorRotation))
			{
				OccupiedStartPoints.Add(PlayerStart);
			}
		}
		else if (PlayerStart->PlayerStartTag == "BackUp")
		{
			BackUpStartPoints.Add(PlayerStart);
		}
	}
	OccupiedStartPoints.RemoveAll([&World, &Team](const APlayerStart* start)
	{
		for (TActorIterator<AShooterCharacter> It(World); It; ++It)
		{
			AShooterCharacter* SC = *It;
			if (!SC || SC->Team == Team) 
				continue;
			if (FVector::Dist(start->GetActorLocation(), SC->GetActorLocation()) < 1000.0f)
			{
				return true;
			}
		}
		return false;
	});
	
	UnOccupiedStartPoints.RemoveAll([&World, &Team](const APlayerStart* start)
	{
		for (TActorIterator<AShooterCharacter> It(World); It; ++It)
		{
			AShooterCharacter* SC = *It;
			if (!SC || SC->Team == Team) 
				continue;
			if (FVector::Dist(start->GetActorLocation(), SC->GetActorLocation()) < 1000.0f)
			{
				return true;
			}
		}
		return false;
	});
	if (FoundPlayerStart == nullptr)
	{
		if (UnOccupiedStartPoints.Num() > 0)
		{
			FoundPlayerStart = UnOccupiedStartPoints[FMath::RandRange(0, UnOccupiedStartPoints.Num() - 1)];
		}
		else if (OccupiedStartPoints.Num() > 0)
		{
			FoundPlayerStart = OccupiedStartPoints[FMath::RandRange(0, OccupiedStartPoints.Num() - 1)];
		}else if (UnOccupiedStartPoints.IsEmpty() && OccupiedStartPoints.IsEmpty())
		{
			FoundPlayerStart = BackUpStartPoints[FMath::RandRange(0, BackUpStartPoints.Num() - 1)];
		}
	}
	return FoundPlayerStart;
}

bool AShooterGameMode::ReadyToEndMatch_Implementation()
{
	if (AShooterGameState* GS = GetGameState<AShooterGameState>())
	{
		if (GS->BlueTeamScore >= 10 || GS->RedTeamScore >= 10)
		{
			return true;
		}
	}
	return false;
}

void AShooterGameMode::HandleMatchHasEnded()
{
	Super::HandleMatchHasEnded();
	GetWorld()->GetTimerManager().SetTimer(
	RestartTimer,
	this,
	&AShooterGameMode::RestartGame,
	5.0f,
	false);
	if (AShooterGameState* GS = GetGameState<AShooterGameState>())
	{
		if (GS->BlueTeamScore >= 10)
		{
			GS->SendAlert("BLUE TEAM WINS", FLinearColor::Blue, 5.0f);
		}else if (GS->RedTeamScore >= 10)
		{
			GS->SendAlert("RED TEAM WINS", FLinearColor::Red, 5.0f);
		}
	}
	SaveGame(false);
}

void AShooterGameMode::HandleMatchIsWaitingToStart()
{
	Super::HandleMatchIsWaitingToStart();

	if (UMultiSaveSystem* MSS = GetGameInstance()->GetSubsystem<UMultiSaveSystem>())
	{
		
		MSS->LoadGroundTruthToSlot();
	}
}

