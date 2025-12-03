// Copyright 2025 Scott Tang (ruit@usc.edu)

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ShooterCharacter.h"
#include "ShooterPlayerController.h"
#include "ShooterGameState.h"
#include "ShooterGameMode.h"
#include "ShooterBPLibrary.generated.h"

/**
 * 
 */
UCLASS()
class MULTI_API UShooterBPLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Multi")
	static class AShooterCharacter* GetShooterCharacter(const UObject* WorldContextObject, int32 PlayerIndex);

	UFUNCTION(BlueprintPure, Category="Multi")
	static class AShooterPlayerController* GetShooterController(const UObject* WorldContextObject, int32 PlayerIndex);

	UFUNCTION(BlueprintPure, Category="Multi")
	static class AShooterGameMode* GetShooterGameMode(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category="Multi")
	static class AShooterGameState* GetShooterGameState(const UObject* WorldContextObject);



};

