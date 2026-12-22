#include "Enemies/ChronosEnemyAIController.h"

#include "Enemies/ChronosEnemyBase.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
	/** O alvo precisa andar isto (cm) para o caminho ser recalculado. */
	constexpr float RepathDistance = 50.0f;
}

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
	bIsChasing = false;
}

void AChronosEnemyAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Patrulha e perseguicao esperam enquanto o inimigo ataca ou esta atordoado.
	AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(GetPawn());
	if (Enemy && (Enemy->IsAttacking() || Enemy->IsStaggered() || Enemy->IsInterrupted()))
	{
		return;
	}

	if (Enemy)
	{
		const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
		const APawn* Player = PlayerController ? PlayerController->GetPawn() : nullptr;
		UpdateAggro(*Enemy, Player);
		if (bIsChasing)
		{
			UpdateChase(*Enemy, *Player);
			return;
		}
	}

	if (!bIsWaiting)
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
	// Perseguindo, quem decide o proximo movimento e o UpdateChase.
	if (!bIsChasing)
	{
		ScheduleNextMove();
	}
}

void AChronosEnemyAIController::UpdateAggro(const AChronosEnemyBase& Enemy, const APawn* Player)
{
	const float Distance = Player ? FVector::Dist(Enemy.GetActorLocation(), Player->GetActorLocation()) : 0.0f;

	if (!bIsChasing)
	{
		if (Player && Distance <= Enemy.AggroRadius && (!Enemy.bDetectionLineOfSight || LineOfSightTo(Player)))
		{
			bIsChasing = true;
			bIsWaiting = false;
			StopMovement();
		}
	}
	else if (!Player || Distance > Enemy.LeashRadius)
	{
		bIsChasing = false;
		StopMovement();
		ScheduleNextMove();
	}
}

void AChronosEnemyAIController::UpdateChase(AChronosEnemyBase& Enemy, const APawn& Player)
{
	FVector Destination;
	if (!Enemy.GetEngagementDestination(Player, Destination))
	{
		if (GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			StopMovement();
		}
		Enemy.FaceTarget(Player);
		return;
	}

	if (GetMoveStatus() == EPathFollowingStatus::Idle
		|| FVector::Dist(Destination, ChaseDestination) > RepathDistance)
	{
		ChaseDestination = Destination;
		MoveToLocation(Destination);
	}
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
	// Quem voa se move sozinho: o path following o puxaria para o chao.
	const AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(GetPawn());
	if (Enemy && !Enemy->UsesNavPatrol())
	{
		ScheduleNextMove();
		return;
	}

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
