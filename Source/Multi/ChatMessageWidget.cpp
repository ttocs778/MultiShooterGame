// Copyright 2025 Scott Tang (ruit@usc.edu)


#include "ChatMessageWidget.h"

void UChatMessageWidget::AddChatMessage(EShooterTeam Team, const FString& SenderName, const FString& MessageText)
{
	// Channel display
	if (Channel)
	{
		if (Team == EShooterTeam::None)
		{
			Channel->SetText(FText::FromString("[All]"));
			Channel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		}
		else
		{
			Channel->SetText(FText::FromString("[Team]"));

			// Color based on team
			Channel->SetColorAndOpacity(
				Team == EShooterTeam::Red ?
				FSlateColor(FLinearColor::Red) :
				FSlateColor(FLinearColor::Blue)
			);
		}
	}

	if (Sender)
		Sender->SetText(FText::FromString(SenderName));

	if (Text)
		Text->SetText(FText::FromString(":"));

	if (Message)
		Message->SetText(FText::FromString(MessageText));
}
