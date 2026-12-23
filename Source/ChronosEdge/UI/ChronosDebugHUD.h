#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ChronosDebugHUD.generated.h"

class UChronosCombatComponent;
class UChronosComponent;

/**
 * HUD de teste: desenha a pausa, a tela de morte, o mira do gancho, marcador de lock-on, Chronos, stamina, HP e avisos de combate do pawn controlado, barras dos inimigos e textos flutuantes direto no Canvas.
 * Somente leitura dos componentes. Cada parte some quando o widget UMG correspondente existe
 * (do AChronosPlayerCharacter ou sobre o inimigo).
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
	/** Chronos, stamina, HP e gancho do jogador. */
	void DrawPlayerBars(const APawn& Pawn, const UChronosComponent& Chronos);
	/** COMBO!, PARRY PERFEITO!, STAGGER etc. */
	void DrawCombatMessages(const UChronosCombatComponent& Combat);
	void DrawEnemyBars();
	void DrawLockOnMarker();
	/** Mira no centro da tela e marcador no alvo que o gancho pegaria. */
	void DrawGrappleAim();
	void DrawPauseOverlay();
	void DrawDeathOverlay();
	/** Escurece a tela e escreve Text no centro. */
	void DrawCenteredOverlay(const FString& Text, const FLinearColor& Shade);
	/** True se algum dos pontos da linha de tela esta tapado, medido na profundidade de Anchor. */
	bool IsScreenSpanBlocked(float Left, float Right, float ScreenY, const FVector& Anchor, const AActor* Enemy) const;
	void DrawFloatingTexts();
};
