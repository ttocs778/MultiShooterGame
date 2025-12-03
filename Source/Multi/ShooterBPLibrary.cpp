// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "ShooterBPLibrary.h"

#include "Kismet/GameplayStatics.h"

AShooterCharacter* UShooterBPLibrary::GetShooterCharacter(const UObject* WorldContextObject, int32 PlayerIndex)
{
	return Cast<AShooterCharacter>(UGameplayStatics::GetPlayerCharacter(WorldContextObject, PlayerIndex));
}

AShooterPlayerController* UShooterBPLibrary::GetShooterController(const UObject* WorldContextObject, int32 PlayerIndex)
{
	return Cast<AShooterPlayerController>(UGameplayStatics::GetPlayerController(WorldContextObject, PlayerIndex));
}

AShooterGameMode* UShooterBPLibrary::GetShooterGameMode(const UObject* WorldContextObject)
{
	return Cast<AShooterGameMode>(UGameplayStatics::GetGameMode(WorldContextObject));
}

AShooterGameState* UShooterBPLibrary::GetShooterGameState(const UObject* WorldContextObject)
{
	return Cast<AShooterGameState>(UGameplayStatics::GetGameState(WorldContextObject));
}
