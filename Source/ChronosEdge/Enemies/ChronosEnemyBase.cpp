#include "Enemies/ChronosEnemyBase.h"

#include "Chronos/ChronosTimeSubsystem.h"
#include "Enemies/ChronosEnemyAIController.h"
#include "Engine/World.h"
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

void AChronosEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	if (UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>())
	{
		TimeSubsystem->RegisterActor(this);
	}
}

void AChronosEnemyBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>())
	{
		TimeSubsystem->UnregisterActor(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AChronosEnemyBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Antes do BeginPlay nao ha o que reaplicar: o registro cobre o controller.
	UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>();
	if (TimeSubsystem && HasActorBegunPlay())
	{
		TimeSubsystem->RegisterActor(this);
	}
}
