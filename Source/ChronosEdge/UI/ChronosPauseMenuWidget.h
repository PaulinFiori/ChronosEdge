#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChronosPauseMenuWidget.generated.h"

class AChronosPlayerCharacter;

/** Base do menu de pausa (WBP_PauseMenu): aparece e some com o OnPauseToggled do jogador. */
UCLASS()
class CHRONOSEDGE_API UChronosPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Chronos|Pause")
	void BindToPlayer(AChronosPlayerCharacter* InPlayer);

	/** Ligar no botao "Continuar". */
	UFUNCTION(BlueprintCallable, Category = "Chronos|Pause")
	void ResumeGame();

	/** Ligar no botao "Reiniciar". Vale com o jogador vivo ou morto. */
	UFUNCTION(BlueprintCallable, Category = "Chronos|Pause")
	void RestartArena();

private:
	UFUNCTION()
	void HandlePauseToggled(bool bPaused);

	TWeakObjectPtr<AChronosPlayerCharacter> Player;
};
