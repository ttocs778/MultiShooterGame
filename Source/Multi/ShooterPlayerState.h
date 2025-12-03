// Copyright 2025 Scott Tang (ruit@usc.edu)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ShooterPlayerState.generated.h"

UENUM(BlueprintType)
enum class EShooterTeam : uint8
{
	/* Team not assigned yet*/
	None,
	/* On red team */
	Red,
	/* On blue team */
	Blue
};

/**
 * 
 */
UCLASS()
class MULTI_API AShooterPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AShooterPlayerState();
	
	UPROPERTY(Replicated)
	EShooterTeam Team = EShooterTeam::None;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Audio")
	TMap<int32, USoundBase*> StreakSounds;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlayStreakSound(int32 Num);

	UFUNCTION()
	void AddKill(AShooterPlayerState* Victim);

	UPROPERTY(Replicated)
	int32 KillStreak = 0;
	UPROPERTY(Replicated)
	bool bPlayerReady = false;
	UFUNCTION()
	void ResetKillStreak(AShooterPlayerState* Killer);

	UFUNCTION()
	void AddToKillStreak();

	float RespawnTimeRemaining = 0.0f;
	bool bLocalPlayerDead = false;

	UFUNCTION(Server, Reliable)
	void SendChatMessage(EShooterTeam PlayerTeam, const FString& SenderName, const FString& MessageText);
	UFUNCTION(Client, Reliable)
	void ReceiveChatMessage(EShooterTeam PlayerTeam, const FString& SenderName, const FString& MessageText);
	UFUNCTION(Server, Reliable)
	void ServerSetReady(bool bIsReady);
};
