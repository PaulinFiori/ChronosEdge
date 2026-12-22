#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ChronosDebugHUD.generated.h"

/**
 * HUD de teste: desenha Chronos, stamina, HP e avisos de combate do pawn controlado, barras dos inimigos e textos flutuantes direto no Canvas.
 * Somente leitura dos componentes; sera substituida pela HUD em UMG.
 */
UCLASS()
class CHRONOSEDGE_API AChronosDebugHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/**
	 * True se uma parede (canal Visibility) ou a capsula do jogador esta entre From e To.
	 * O inimigo dono da barra e ignorado.
	 */
	static bool IsViewBlocked(const UWorld& World, const FVector& From, const FVector& To,
		const AActor* Enemy, const ACharacter* Player);

private:
	void DrawEnemyBars();
	void DrawFloatingTexts();
};
