#include "UI/ChronosPauseMenuWidget.h"

#include "Character/ChronosPlayerCharacter.h"
#include "Engine/World.h"

void UChronosPauseMenuWidget::BindToPlayer(AChronosPlayerCharacter* InPlayer)
{
	Player = InPlayer;
	if (InPlayer)
	{
		InPlayer->OnPauseToggled.AddUniqueDynamic(this, &UChronosPauseMenuWidget::HandlePauseToggled);
		HandlePauseToggled(InPlayer->GetWorld()->IsPaused());
	}
}

void UChronosPauseMenuWidget::ResumeGame()
{
	AChronosPlayerCharacter* Character = Player.Get();
	if (Character && Character->GetWorld()->IsPaused())
	{
		Character->TogglePause();
	}
}

void UChronosPauseMenuWidget::RestartArena()
{
	if (AChronosPlayerCharacter* Character = Player.Get())
	{
		ResumeGame();
		Character->ReloadArena();
	}
}

void UChronosPauseMenuWidget::HandlePauseToggled(bool bPaused)
{
	SetVisibility(bPaused ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
