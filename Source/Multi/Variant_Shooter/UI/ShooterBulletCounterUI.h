// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ChatMessageWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/CheckBox.h"
#include "Components/CircularThrobber.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "ShooterBulletCounterUI.generated.h"

enum class EShooterTeam : uint8;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEditableTextBoxCommittedEvent, const FText&, Text, ETextCommit::Type, CommitMethod);
/**
 *  Simple bullet counter UI widget for a first person shooter game
 */
UCLASS(abstract)
class MULTI_API UShooterBulletCounterUI : public UUserWidget
{
	GENERATED_BODY()
	
public:

	/** Allows Blueprint to update sub-widgets with the new bullet count */
	UFUNCTION(BlueprintImplementableEvent, Category="Shooter", meta=(DisplayName = "UpdateBulletCounter"))
	void BP_UpdateBulletCounter(int32 MagazineSize, int32 BulletCount);

	/** Allows Blueprint to update sub-widgets with the new life total and play a damage effect on the HUD */
	UFUNCTION(BlueprintImplementableEvent, Category="Shooter", meta=(DisplayName = "Damaged"))
	void BP_Damaged(float LifePercent);

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void ShowAlert(const FString& Text, FLinearColor Color, float Duration);
	void HideAlert();
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> RedScore;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> BlueScore;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> MyScore;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Timer;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> StartGame;
	
	UPROPERTY(meta = (BindWidget))
	UVerticalBox* ChatBox;
	UPROPERTY(meta = (BindWidget))
	UScrollBox* ChatScrollBox;
	UPROPERTY(meta = (BindWidget))
	UVerticalBox* ChatMessage;
	UPROPERTY(meta = (BindWidget))
	UHorizontalBox* ChatEntry;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* ChatTeam;
	UPROPERTY(meta = (BindWidget))
	UEditableTextBox* ChatTextBox;
	UPROPERTY(meta = (BindWidget))
	UImage* TagImage;
	UPROPERTY(meta = (BindWidget))
	UCheckBox* ReadyCheckBox;
	UPROPERTY(meta = (BindWidget))
	UCircularThrobber* CircularThrobber;
	FTimerHandle AlertTimer;
	UPROPERTY(BlueprintAssignable,
	Category="TextBox|Event")
	FOnEditableTextBoxCommittedEvent  OnTextCommitted;
	UPROPERTY(EditAnywhere, Category="Chat")
	TSubclassOf<UChatMessageWidget> ChatMessageClass;
	UFUNCTION()
	void AddChatMessage(EShooterTeam Team, const FString& SenderName, const FString& MessageText);
	UFUNCTION()
	void BeginChatInput(bool bTeamChat);
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	UFUNCTION()
	void HandleChatTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	UFUNCTION()
	void HandleReadyCheckChanged(bool bIsChecked);
	UPROPERTY(EditDefaultsOnly)
	TArray<TObjectPtr<UMaterialInterface>> TagMaterials;
	UFUNCTION()
	void UpdateTagDisplay(int32 Index);
};

