// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShooterPlayerState.h"
#include "GameFramework/GameMode.h"
#include "ShooterGameMode.generated.h"



/**
 *  Simple GameMode for a first person shooter game
 *  Manages game UI
 *  Keeps track of team scores
 */
UCLASS(abstract)
class MULTI_API AShooterGameMode : public AGameMode
{
	GENERATED_BODY()
	
protected:
	/** Map of scores by team ID */
	TMap<uint8, int32> TeamScores;

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
public:
	AShooterGameMode();
	/** Increases the score for the given team */
	void IncrementTeamScore(uint8 TeamByte);

	void GenericPlayerInitialization(AController* C) override;

	virtual bool ShouldSpawnAtStartSpot(AController* Player) override;

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	// Time (in seconds) before the match wills tart
	UPROPERTY(EditDefaultsOnly)
	float WaitingToStartDuration = 5.0f;

	virtual bool ReadyToEndMatch_Implementation() override;

	virtual void HandleMatchHasEnded() override;

	virtual void HandleMatchIsWaitingToStart() override;

	virtual void HandleMatchHasStarted() override;

	UFUNCTION()
	void SaveGame(bool bAsync);
	FTimerHandle RestartTimer;
	FTimerHandle SaveTimer;

};

