#include "Enemies/ChronosEnemyBase.h"

#include "Enemies/ChronosEnemyAIController.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	const FName EnemyTag(TEXT("Enemy"));
}

AChronosEnemyBase::AChronosEnemyBase()
{
	Tags.Add(EnemyTag);

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AChronosEnemyAIController::StaticClass();

	// O inimigo olha para a direcao em que anda, em vez de girar junto com o controller.
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
}
