// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "ShooterGameState.h"

#include "ShooterBPLibrary.h"
#include "ShooterGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AShooterGameState::AShooterGameState()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AShooterGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	int32 TotalPlayers = PlayerArray.Num();

	bool bCanCountDown =
		TotalPlayers > 0 &&
		NumPlayersReady == TotalPlayers;
	if (bCanCountDown && GetMatchState() == MatchState::WaitingToStart)
	{
		WaitingToStartTime -= DeltaSeconds;

		if (WaitingToStartTime <= 0.0f)
		{
			WaitingToStartTime = 0.0f;

			if (HasAuthority()) {
				if (AShooterGameMode* GameMode = UShooterBPLibrary::GetShooterGameMode(this))
				{
					GameMode->StartMatch();
					SendAlert(TEXT("Match Started!"), FLinearColor::Green, 3.0f);
				}
			}
		}
	}
}

void AShooterGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AShooterGameState, RedTeamScore);
	DOREPLIFETIME(AShooterGameState, BlueTeamScore);
	DOREPLIFETIME_CONDITION(AShooterGameState, WaitingToStartTime, COND_InitialOnly);
	DOREPLIFETIME(AShooterGameState, NumPlayersReady);
}

void AShooterGameState::HandleMatchIsWaitingToStart()
{
	Super::HandleMatchIsWaitingToStart();
	if (GetLocalRole() == ROLE_Authority)
	{
		WaitingToStartTime = GetDefaultGameMode<AShooterGameMode>()->WaitingToStartDuration;
	}
}



void AShooterGameState::SendAlert_Implementation(const FString& Text, FLinearColor Color, float Duration)
{
	if (AShooterPlayerController* PC = UShooterBPLibrary::GetShooterController(this, 0))
	{
		if (PC->IsLocalController())
		{
			PC->Alert(Text, Color, Duration);
		}
	}
}

