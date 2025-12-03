// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "ShooterPlayerState.h"
#include "ShooterBulletCounterUI.h"
#include "ShooterBPLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AShooterPlayerState::AShooterPlayerState()
{
	SetNetUpdateFrequency(4);
}

void AShooterPlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AShooterPlayerState, Team);
	DOREPLIFETIME(AShooterPlayerState, KillStreak);
	DOREPLIFETIME(AShooterPlayerState, bPlayerReady);
}

void AShooterPlayerState::AddKill(AShooterPlayerState* Victim)
{
	if (!Victim || Victim == this) return;
	
	SetScore(GetScore() + 1);

	if (AShooterGameState* GS = UShooterBPLibrary::GetShooterGameState(this))
	{
		if (Team == EShooterTeam::Red)
			GS->RedTeamScore++;
		else if (Team == EShooterTeam::Blue)
			GS->BlueTeamScore++;
	}


	AddToKillStreak();


	Victim->ResetKillStreak(this);
}

void AShooterPlayerState::ResetKillStreak(AShooterPlayerState* Killer)
{
	if (KillStreak >= 3 && Killer)
	{
		if (AShooterGameState* GS = UShooterBPLibrary::GetShooterGameState(this))
		{
			const FString Msg = FString::Printf(
				TEXT("%s ended %s's streak!"),
				*Killer->GetPlayerName(),
				*GetPlayerName()
			);

			FLinearColor Color = (Killer->Team == EShooterTeam::Red)
				? FLinearColor::Red
				: FLinearColor::Blue;

			GS->SendAlert(Msg, Color, 2.5f);
		}
	}

	KillStreak = 0;
}

void AShooterPlayerState::AddToKillStreak()
{
	KillStreak++;
	
	if (KillStreak == 3 || KillStreak == 5 || KillStreak == 7 || KillStreak == 9)
	{
		if (AShooterGameState* GS = UShooterBPLibrary::GetShooterGameState(this))
		{
			FString Text;
			switch (KillStreak)
			{
			case 3: Text = FString::Printf(TEXT("%s is on a killing spree!"), *GetPlayerName()); break;
			case 5: Text = FString::Printf(TEXT("%s is DOMINATING!"), *GetPlayerName()); break;
			case 7: Text = FString::Printf(TEXT("%s is UNSTOPPABLE!"), *GetPlayerName()); break;
			case 9: Text = FString::Printf(TEXT("%s is GODLIKE!!!"), *GetPlayerName()); break;
			}

			GS->SendAlert(Text, Team == EShooterTeam::Red ? FLinearColor::Red : FLinearColor::Blue, 2.5f);
		}

		MulticastPlayStreakSound(KillStreak);
	}
}

void AShooterPlayerState::ServerSetReady_Implementation(bool bIsReady)
{
	if (bPlayerReady == bIsReady)
	{
		return;
	}

	bPlayerReady = bIsReady;

	if (AShooterGameState* GS = GetWorld()->GetGameState<AShooterGameState>())
	{
		if (bPlayerReady)
		{
			GS->NumPlayersReady++;
		}
		else
		{
			GS->NumPlayersReady--;
		}
	}
	
}

void AShooterPlayerState::SendChatMessage_Implementation(EShooterTeam PlayerTeam, const FString& SenderName,
                                                         const FString& MessageText)
{
	AGameStateBase* GS = GetWorld()->GetGameState();
	if (!GS) return;

	// Loop all players
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (AShooterPlayerState* OtherPS = Cast<AShooterPlayerState>(PS))
		{
			// Team filtering: None = All chat
			if (PlayerTeam == EShooterTeam::None || OtherPS->Team == PlayerTeam)
			{
				OtherPS->ReceiveChatMessage(PlayerTeam, SenderName, MessageText);
			}
		}
	}
	
}

void AShooterPlayerState::ReceiveChatMessage_Implementation(EShooterTeam PlayerTeam, const FString& SenderName,
	const FString& MessageText)
{
	if (AShooterPlayerController* PC = Cast<AShooterPlayerController>(GetOwner()))
	{
		if (PC->BulletCounterUI)
		{
			PC->BulletCounterUI->AddChatMessage(PlayerTeam, SenderName, MessageText);
		}
	}
}

void AShooterPlayerState::MulticastPlayStreakSound_Implementation(int32 Num)
{
		UGameplayStatics::PlaySound2D(GetWorld(), StreakSounds[Num]);
}


