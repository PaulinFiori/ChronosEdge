#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChronosDeathScreenWidget.generated.h"

class AChronosPlayerCharacter;

/** Base da tela de morte (WBP_DeathScreen): aparece no OnPlayerDied e se esconde durante a pausa. */
UCLASS()
class CHRONOSEDGE_API UChronosDeathScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Chronos|Death")
	void BindToPlayer(AChronosPlayerCharacter* InPlayer);

	/** Ligar no botao "Reiniciar". So recarrega com o jogador morto. */
	UFUNCTION(BlueprintCallable, Category = "Chronos|Death")
	void RestartArena();

private:
	UFUNCTION()
	void HandlePlayerDied();

	UFUNCTION()
	void HandlePauseToggled(bool bPaused);

	void UpdateVisibility(bool bPaused);

	TWeakObjectPtr<AChronosPlayerCharacter> Player;
};
