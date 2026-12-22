#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ChronosEnemyBase.generated.h"

/**
 * Classe base dos inimigos comuns (Drone, Atirador, Espadachim).
 * Recebe a tag "Enemy" e e possuida automaticamente por um AChronosEnemyAIController.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	AChronosEnemyBase();
};
