#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ChronosDebugHUD.generated.h"

/**
 * HUD de teste: desenha a barra de Chronos do pawn controlado direto no Canvas.
 * Somente leitura do UChronosComponent; sera substituida pela HUD em UMG.
 */
UCLASS()
class CHRONOSEDGE_API AChronosDebugHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
