#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ChronosEnemyAIController.generated.h"

/**
 * Patrulha em loop ao redor da origem e perseguicao do jogador (AggroRadius / LeashRadius
 * do inimigo). Ataque e stagger pausam as duas. Requer um NavMeshBoundsVolume no nivel.
 * A velocidade segue o CustomTimeDilation do Pawn (Chronos) pelo CharacterMovement.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	/** Raio da patrulha em cm, medido a partir do ponto onde o inimigo foi possuido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol", meta = (ClampMin = "0.0"))
	float PatrolRadius = 800.0f;

	/** Pausa em segundos antes de cada deslocamento. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol", meta = (ClampMin = "0.1"))
	float WaitTime = 1.5f;

	virtual void Tick(float DeltaTime) override;

	/** Tempo de pausa ja acumulado, em segundos na escala do inimigo. */
	float GetWaitElapsed() const { return WaitElapsed; }

	/** True entre a deteccao do jogador e o leash. */
	UFUNCTION(BlueprintPure, Category = "AI")
	bool IsChasing() const { return bIsChasing; }

	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	void ScheduleNextMove();
	void MoveToNextPatrolPoint();
	void UpdateAggro(const class AChronosEnemyBase& Enemy, const APawn* Player);
	void UpdateChase(class AChronosEnemyBase& Enemy, const APawn& Player);

	FVector PatrolOrigin = FVector::ZeroVector;
	float WaitElapsed = 0.0f;
	bool bIsWaiting = false;
	bool bIsChasing = false;
	FVector ChaseDestination = FVector::ZeroVector;
};
