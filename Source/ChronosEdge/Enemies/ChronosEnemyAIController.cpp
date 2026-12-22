#include "Enemies/ChronosEnemyAIController.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

void AChronosEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (InPawn)
	{
		PatrolOrigin = InPawn->GetActorLocation();
		// Comeca apos a espera, dando tempo para o NavMesh estar pronto.
		ScheduleNextMove();
	}
}

void AChronosEnemyAIController::OnUnPossess()
{
	// Limpa o timer depois do Super: abortar o movimento pode chamar OnMoveCompleted.
	Super::OnUnPossess();
	GetWorldTimerManager().ClearTimer(PatrolTimerHandle);
}

void AChronosEnemyAIController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);

	// Tambem cobre falha e interrupcao: o loop tenta um novo ponto apos a espera.
	ScheduleNextMove();
}

void AChronosEnemyAIController::ScheduleNextMove()
{
	if (GetPawn())
	{
		GetWorldTimerManager().SetTimer(PatrolTimerHandle, this,
			&AChronosEnemyAIController::MoveToNextPatrolPoint, FMath::Max(WaitTime, 0.1f), false);
	}
}

void AChronosEnemyAIController::MoveToNextPatrolPoint()
{
	UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation Destination;

	if (NavSystem && NavSystem->GetRandomReachablePointInRadius(PatrolOrigin, PatrolRadius, Destination))
	{
		MoveToLocation(Destination.Location);
		return;
	}

	// Sem NavMesh ou sem ponto alcancavel: tenta novamente depois.
	ScheduleNextMove();
}
