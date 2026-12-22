#include "Enemies/ChronosEnemyAIController.h"

#include "Enemies/ChronosEnemyBase.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"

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
	// Cancela a pausa depois do Super: abortar o movimento pode chamar OnMoveCompleted.
	Super::OnUnPossess();
	bIsWaiting = false;
}

void AChronosEnemyAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsWaiting)
	{
		return;
	}

	// A patrulha espera enquanto o inimigo ataca ou esta atordoado.
	const AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(GetPawn());
	if (Enemy && (Enemy->IsAttacking() || Enemy->IsStaggered()))
	{
		return;
	}

	// Delta do mundo x dilatacao do Pawn (Chronos ou hitstop). O DeltaTime deste Tick ja vem
	// dilatado pelo controller; escalar de novo aplicaria o fator duas vezes (0.3 x 0.3).
	const float PawnDilation = GetPawn() ? GetPawn()->CustomTimeDilation : 1.0f;
	WaitElapsed += GetWorld()->GetDeltaSeconds() * PawnDilation;

	if (WaitElapsed >= WaitTime - UE_KINDA_SMALL_NUMBER)
	{
		// Antes de mover: MoveToLocation pode concluir na hora e agendar a proxima pausa.
		bIsWaiting = false;
		MoveToNextPatrolPoint();
	}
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
		WaitElapsed = 0.0f;
		bIsWaiting = true;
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
