// Copyright 2025 Scott Tang (ruit@usc.edu)

#pragma once

#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MultiSaveSystem.generated.h"
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAsyncSaveDone);
class UMultiSaveGame;
/**
 * 
 */
UCLASS()
class MULTI_API UMultiSaveSystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TObjectPtr<UMultiSaveGame> MultiSaveGame;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category="SaveGame")
	void SaveGroundTruthToSlot(bool bAsync);
	UFUNCTION(BlueprintCallable, Category="LoadGame")
	void LoadGroundTruthToSlot();
	UPROPERTY(BlueprintAssignable)
	FOnAsyncSaveDone OnAsyncSaveDone;
	void HandleAsyncSaveFinished(const FString&, int32, bool);
	UFUNCTION(BlueprintCallable)
	void SaveBlank();
	UFUNCTION(BlueprintCallable)
	bool DoesSaveExist() const;
};
