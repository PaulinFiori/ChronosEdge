#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ChronosEnemyAIController.generated.h"

/**
 * Patrulha simples em loop: escolhe um ponto alcancavel ao redor da origem,
 * anda ate ele, espera e repete. Requer um NavMeshBoundsVolume no nivel.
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

	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	void ScheduleNextMove();
	void MoveToNextPatrolPoint();

	FVector PatrolOrigin = FVector::ZeroVector;
	float WaitElapsed = 0.0f;
	bool bIsWaiting = false;
};
