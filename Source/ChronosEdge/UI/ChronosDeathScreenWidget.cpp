#include "UI/ChronosDeathScreenWidget.h"

#include "Character/ChronosPlayerCharacter.h"
#include "Combat/ChronosCombatComponent.h"
#include "Engine/World.h"

void UChronosDeathScreenWidget::BindToPlayer(AChronosPlayerCharacter* InPlayer)
{
	Player = InPlayer;
	if (InPlayer)
	{
		InPlayer->GetCombatComponent()->OnPlayerDied.AddUniqueDynamic(this, &UChronosDeathScreenWidget::HandlePlayerDied);
		InPlayer->OnPauseToggled.AddUniqueDynamic(this, &UChronosDeathScreenWidget::HandlePauseToggled);
		UpdateVisibility(InPlayer->GetWorld()->IsPaused());
	}
}

void UChronosDeathScreenWidget::RestartArena()
{
	if (AChronosPlayerCharacter* Character = Player.Get())
	{
		Character->RestartArena();
	}
}

void UChronosDeathScreenWidget::HandlePlayerDied()
{
	UpdateVisibility(Player.IsValid() && Player->GetWorld()->IsPaused());
}

void UChronosDeathScreenWidget::HandlePauseToggled(bool bPaused)
{
	UpdateVisibility(bPaused);
}

void UChronosDeathScreenWidget::UpdateVisibility(bool bPaused)
{
	const bool bShow = !bPaused && Player.IsValid() && Player->GetCombatComponent()->IsDead();
	SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
