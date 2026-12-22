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

	/** Reaplica o fator de tempo ao controller que assumir o inimigo depois do BeginPlay. */
	virtual void PossessedBy(AController* NewController) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
