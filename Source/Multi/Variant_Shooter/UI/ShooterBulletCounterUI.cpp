// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterBulletCounterUI.h"

#include "ShooterBPLibrary.h"
#include "ShooterGameState.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"

void UShooterBulletCounterUI::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	AShooterGameState* GS = UShooterBPLibrary::GetShooterGameState(this);
	if (!GS) return;

	
	RedScore->SetText(FText::AsNumber(GS->RedTeamScore));
	BlueScore->SetText(FText::AsNumber(GS->BlueTeamScore));

	AShooterPlayerController* PC = UShooterBPLibrary::GetShooterController(this, 0);
	if (!PC) return;

	AShooterPlayerState* PS = PC->GetPlayerState<AShooterPlayerState>();
	if (!PS) return;

	MyScore->SetText(FText::AsNumber(PS->GetScore()));

	// If we aren't in progress, show the timer
	if (GS->GetMatchState() == MatchState::WaitingToStart)
	{
		// If we can't see the timer, make it visible
		if (Timer->GetVisibility() != ESlateVisibility::HitTestInvisible)
		{
			Timer->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		FString TimerText = FString::Printf(TEXT("%f"), GS->WaitingToStartTime);
		Timer->SetText(FText::FromString(TimerText));
		TagImage->SetVisibility(ESlateVisibility::Hidden);
	}
	else
	{
		if (Timer->GetVisibility() != ESlateVisibility::Hidden)
		{
			// Hide this because match is in progress
			Timer->SetVisibility(ESlateVisibility::Hidden);
		}
		TagImage->SetVisibility(ESlateVisibility::Visible);
	}

	if (PS->bLocalPlayerDead)
	{
		Timer->SetVisibility(ESlateVisibility::HitTestInvisible);
		StartGame->SetVisibility(ESlateVisibility::HitTestInvisible);
		PS->RespawnTimeRemaining -= InDeltaTime;
		if (PS->RespawnTimeRemaining < 0.0f)
		{
			PS->RespawnTimeRemaining = 0.0f;
			PS->bLocalPlayerDead = false;
			Timer->SetVisibility(ESlateVisibility::Hidden);
			StartGame->SetVisibility(ESlateVisibility::Hidden);
		}
		
		FString DeadText = FString::Printf(TEXT("You are dead :(" ));
		StartGame->SetText(FText::FromString(DeadText));
		StartGame->SetColorAndOpacity(FLinearColor::White);
		FString DeadTimerText = FString::Printf(TEXT("%f"), PS->RespawnTimeRemaining);
		Timer->SetText(FText::FromString(DeadTimerText));
		return;
	}
	 
	if (!ReadyCheckBox)
		return;


	bool bShow = (GS->GetMatchState() == MatchState::WaitingToStart);
	ReadyCheckBox->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	
}

void UShooterBulletCounterUI::ShowAlert(const FString& Text, FLinearColor Color, float Duration)
{
	StartGame->SetVisibility(ESlateVisibility::Visible);
	StartGame->SetText(FText::FromString(Text));
	StartGame->SetColorAndOpacity(Color);
	GetWorld()->GetTimerManager().SetTimer(
		AlertTimer,
		this,
		&UShooterBulletCounterUI::HideAlert,
		Duration,
		false
	);
	
}

void UShooterBulletCounterUI::HideAlert()
{
	StartGame->SetVisibility(ESlateVisibility::Hidden);
}


void UShooterBulletCounterUI::AddChatMessage(EShooterTeam Team, const FString& SenderName, const FString& MessageText)
{

	UChatMessageWidget* NewMessage = NewObject<UChatMessageWidget>(this, ChatMessageClass);
	if (!NewMessage) return;

	// Add it to UI BEFORE setting values (avoids null children issue)
	ChatMessage->AddChild(NewMessage);

	// Set the text values properly inside the message widget
	NewMessage->AddChatMessage(Team, SenderName, MessageText);

	// Force scroll to bottom
	ChatScrollBox->ScrollToEnd();
}

void UShooterBulletCounterUI::BeginChatInput(bool bTeamChat)
{
	ChatEntry->SetVisibility(ESlateVisibility::SelfHitTestInvisible); 

	// Update channel text
	if (bTeamChat)
	{
		ChatTeam->SetText(FText::FromString("[Team]"));
	}
	else
	{
		ChatTeam->SetText(FText::FromString("[All]"));
	}

	// Focus text box
	ChatTextBox->SetFocus();
}

void UShooterBulletCounterUI::NativeConstruct()
{
	Super::NativeConstruct();

	if (ChatTextBox)
	{
		ChatTextBox->OnTextCommitted.AddDynamic(
			this,
			&UShooterBulletCounterUI::HandleChatTextCommitted
		);
	}
	if (ReadyCheckBox)
	{
		ReadyCheckBox->OnCheckStateChanged.AddDynamic(
			this,
			&UShooterBulletCounterUI::HandleReadyCheckChanged);
	}
}

void UShooterBulletCounterUI::NativeDestruct()
{
	if (ChatTextBox)
	{
		ChatTextBox->OnTextCommitted.RemoveDynamic(
			this,
			&UShooterBulletCounterUI::HandleChatTextCommitted
		);
	}
	if (ReadyCheckBox)
	{
		ReadyCheckBox->OnCheckStateChanged.RemoveDynamic(
			this,
			&UShooterBulletCounterUI::HandleReadyCheckChanged);
	}
	Super::NativeDestruct();
}

void UShooterBulletCounterUI::HandleChatTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		FString Committed = Text.ToString();

		if (AShooterPlayerController* PC = UShooterBPLibrary::GetShooterController(this, 0))
		{
			if (AShooterPlayerState* PS = PC->GetPlayerState<AShooterPlayerState>())
			{
				bool bTeamChat = (ChatTeam->GetText().ToString() == "[Team]");
				EShooterTeam UseTeam = bTeamChat ? PS->Team : EShooterTeam::None;

				PS->SendChatMessage(UseTeam, PS->GetPlayerName(), Committed);
			}
		}

		ChatTextBox->SetText(FText::GetEmpty());
		// Hide chat UI if desired
		ChatEntry->SetVisibility(ESlateVisibility::Hidden);
		
		// Return input to game
		if (APlayerController* PC = GetOwningPlayer())
		{
			UWidgetBlueprintLibrary::SetInputMode_GameOnly(PC);
			PC->SetShowMouseCursor(false);
		}
	}
}

void UShooterBulletCounterUI::HandleReadyCheckChanged(bool bIsChecked)
{
	if (AShooterPlayerController* PC = GetOwningPlayer<AShooterPlayerController>())
	{
		if (AShooterPlayerState* PS = PC->GetPlayerState<AShooterPlayerState>())
		{
			PS->ServerSetReady(bIsChecked);
		}
	}
}

void UShooterBulletCounterUI::UpdateTagDisplay(int32 Index)
{
	TagImage->SetBrushFromMaterial(TagMaterials[Index]);
}


