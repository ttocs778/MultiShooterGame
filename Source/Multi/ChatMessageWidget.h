// Copyright 2025 Scott Tang (ruit@usc.edu)

#pragma once

#include "CoreMinimal.h"
#include "ShooterPlayerState.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "ChatMessageWidget.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class MULTI_API UChatMessageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Channel;

	/* Sender name */
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Sender;

	/* Literal colon ":" */
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text;

	/* The actual message text */
	UPROPERTY(meta = (BindWidget))
	UTextBlock* Message;
	UFUNCTION()
	void AddChatMessage(EShooterTeam Team, const FString& SenderName, const FString& MessageText);
};
