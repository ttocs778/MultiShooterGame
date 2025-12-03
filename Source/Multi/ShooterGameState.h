// Copyright 2025 Scott Tang (ruit@usc.edu)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "GameFramework/GameStateBase.h"
#include "ShooterGameState.generated.h"

/**
 * 
 */
UCLASS()
class MULTI_API AShooterGameState : public AGameState
{
	GENERATED_BODY()

public:
	AShooterGameState();
	
	virtual void Tick(float DeltaSeconds) override;
	
	UPROPERTY(Replicated)
	int8 RedTeamScore;

	UPROPERTY(Replicated)
	int8 BlueTeamScore;

	UPROPERTY(Replicated)
	float WaitingToStartTime = 0.0f;
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void HandleMatchIsWaitingToStart() override;
	
	UFUNCTION(NetMulticast, Reliable)
	void SendAlert(const FString& Text, FLinearColor Color, float Duration);
	UPROPERTY(Replicated)
	int32 NumPlayersReady = 0;
};
