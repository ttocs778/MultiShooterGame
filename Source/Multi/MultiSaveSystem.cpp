// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "MultiSaveSystem.h"
#include "TagActor.h"
#include "MultiSaveGame.h"

void UMultiSaveSystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);\
	MultiSaveGame = NewObject<UMultiSaveGame>(this);
}

void UMultiSaveSystem::SaveGroundTruthToSlot(bool bAsync)
{
	const FString SlotName = TEXT("SaveGame");
	const int32 UserIndex = 0;
	if (bAsync)
	{
		UGameplayStatics::AsyncSaveGameToSlot(
			MultiSaveGame,
			SlotName,
			UserIndex,
			FAsyncSaveGameToSlotDelegate::CreateUObject(
				this,
				&UMultiSaveSystem::HandleAsyncSaveFinished
			)
		);
		return;
	}
	UGameplayStatics::SaveGameToSlot(MultiSaveGame, SlotName, UserIndex);
}

void UMultiSaveSystem::LoadGroundTruthToSlot()
{
	const FString SlotName = TEXT("SaveGame");
	const int32 UserIndex = 0;
	USaveGame* NewSaveGame = UGameplayStatics::LoadGameFromSlot(SlotName,UserIndex);
	if (!NewSaveGame)
	{
		MultiSaveGame = NewObject<UMultiSaveGame>(this);
	}
	else
	{
		MultiSaveGame = Cast<UMultiSaveGame>(NewSaveGame);
		for (auto& SaveData : MultiSaveGame->TagActors)
		{
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Location = FVector(SaveData.Transform.GetLocation());
			const FRotator Rotation = FRotator(SaveData.Transform.GetRotation());
			const FVector Scale = FVector(SaveData.Transform.GetScale3D());
			ATagActor* Tag = GetWorld()->SpawnActor<ATagActor>(
				SaveData.ClassType,
				Location,
				FRotator::ZeroRotator,
				SpawnParameters
			);
			Tag->SetActorRotation(Rotation);
			Tag->SetActorScale3D(Scale);
		}

	}
	
}

void UMultiSaveSystem::HandleAsyncSaveFinished(const FString&, int32, bool)
{
	OnAsyncSaveDone.Broadcast();
}

void UMultiSaveSystem::SaveBlank()
{
	const FString SlotName = TEXT("SaveGame");
	const int32 UserIndex = 0;
	
	UMultiSaveGame* NewSave = NewObject<UMultiSaveGame>(this);
	
	MultiSaveGame = NewSave;

	UGameplayStatics::SaveGameToSlot(MultiSaveGame, SlotName, UserIndex);
}

bool UMultiSaveSystem::DoesSaveExist() const
{
	const FString SlotName = TEXT("SaveGame");
	const int32 UserIndex = 0;

	return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}
