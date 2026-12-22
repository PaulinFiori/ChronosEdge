#include "Character/GrappleComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Character/ChronosLockOnComponent.h"
#include "CollisionQueryParams.h"
#include "Combat/ChronosCombatComponent.h"
#include "DrawDebugHelpers.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	const FName GrapplePointTag(TEXT("GrapplePoint"));
	constexpr float DebugDrawDuration = 2.0f;
	/** Menos que isto (cm) alem da distancia de parada nao vale um puxao. */
	constexpr float PullMinimumTravel = 10.0f;
}

UGrappleComponent::UGrappleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	GrapplePointClass = FSoftObjectPath(TEXT("/Game/Blueprints/BP_GrapplePoint.BP_GrapplePoint_C"));
}

bool UGrappleComponent::GetView(FVector& OutLocation, FVector& OutForward) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	const APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager && GetWorld())
	{
		CameraManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
	}
	if (!CameraManager)
	{
		return false;
	}

	OutLocation = CameraManager->GetCameraLocation();
	OutForward = CameraManager->GetCameraRotation().Vector();
	return true;
}

bool UGrappleComponent::HasLineOfSight(const FVector& From, const AActor& Target) const
{
	if (!bRequireLineOfSight)
	{
		return true;
	}

	UWorld* World = GetWorld();
	FHitResult HitResult;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GrappleLineOfSight), false, GetOwner());
	const bool bHit = World->LineTraceSingleByChannel(
		HitResult, From, Target.GetActorLocation(), ECC_Visibility, QueryParams);
	if (!bHit || HitResult.GetActor() == &Target)
	{
		return true;
	}

	if (bDrawDebug)
	{
		DrawDebugLine(World, From, HitResult.ImpactPoint, FColor::Red, false, DebugDrawDuration, 0, 1.5f);
		DrawDebugSphere(World, HitResult.ImpactPoint, 16.0f, 8, FColor::Red, false, DebugDrawDuration, 0, 1.5f);
	}
	return false;
}

float UGrappleComponent::GetAimDot(const AActor& Target) const
{
	FVector ViewLocation, ViewForward;
	if (!GetView(ViewLocation, ViewForward))
	{
		return -1.0f;
	}
	return FVector::DotProduct(ViewForward, (Target.GetActorLocation() - ViewLocation).GetSafeNormal());
}

AActor* UGrappleComponent::FindBestGrappleTarget() const
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	FVector CameraLocation, CameraForward;
	if (!Owner || !World || !GetView(CameraLocation, CameraForward))
	{
		return nullptr;
	}

	TArray<AActor*> CandidateActors;
	UGameplayStatics::GetAllActorsWithTag(World, GrapplePointTag, CandidateActors);
	// Sem carga sincrona: se ha um ponto desta classe no nivel, ela ja esta carregada.
	if (UClass* PointClass = GrapplePointClass.Get())
	{
		for (TActorIterator<AActor> It(World, PointClass); It; ++It)
		{
			CandidateActors.AddUnique(*It);
		}
	}

	const FVector OwnerLocation = Owner->GetActorLocation();
	const float GrappleRangeSq = FMath::Square(FMath::Max(0.0f, GrappleRange));
	const UChronosLockOnComponent* LockOn = Owner->FindComponentByClass<UChronosLockOnComponent>();
	const float ClampedMaxAngle = FMath::Clamp(
		LockOn && LockOn->IsLockedOn() ? LockOnAimAngleDegrees : MaxAimAngleDegrees, 0.0f, 180.0f);
	const float MinAimDot = FMath::Cos(FMath::DegreesToRadians(ClampedMaxAngle));

	AActor* BestTarget = nullptr;
	float BestAimDot = -2.0f;

	for (AActor* Candidate : CandidateActors)
	{
		if (!IsValid(Candidate) || Candidate == Owner
			|| FVector::DistSquared(OwnerLocation, Candidate->GetActorLocation()) > GrappleRangeSq)
		{
			continue;
		}

		const float AimDot = GetAimDot(*Candidate);
		if (AimDot < MinAimDot || AimDot <= BestAimDot || !HasLineOfSight(CameraLocation, *Candidate))
		{
			continue;
		}

		BestAimDot = AimDot;
		BestTarget = Candidate;
	}

	return BestTarget;
}

AChronosEnemyBase* UGrappleComponent::FindEnemyPullTarget() const
{
	const AActor* Owner = GetOwner();
	FVector CameraLocation, CameraForward;
	if (!Owner || !GetWorld() || !GetView(CameraLocation, CameraForward))
	{
		return nullptr;
	}

	const FVector OwnerLocation = Owner->GetActorLocation();
	auto CanPull = [&](const AChronosEnemyBase& Enemy)
	{
		return !Enemy.IsDead()
			&& FVector::DistSquared(OwnerLocation, Enemy.GetActorLocation()) <= FMath::Square(GrappleRange)
			&& Enemy.CanBePulledFrom(*Owner, EnemyPullStopDistance, PullMinimumTravel)
			&& HasLineOfSight(CameraLocation, Enemy);
	};

	const UChronosLockOnComponent* LockOn = Owner->FindComponentByClass<UChronosLockOnComponent>();
	if (AChronosEnemyBase* Locked = LockOn ? LockOn->GetTarget() : nullptr)
	{
		return CanPull(*Locked) ? Locked : nullptr;
	}

	const float MinAimDot = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(MaxAimAngleDegrees, 0.0f, 180.0f)));
	AChronosEnemyBase* BestEnemy = nullptr;
	float BestAimDot = -2.0f;

	for (TActorIterator<AChronosEnemyBase> It(GetWorld()); It; ++It)
	{
		const float AimDot = GetAimDot(**It);
		if (AimDot >= MinAimDot && AimDot > BestAimDot && CanPull(**It))
		{
			BestAimDot = AimDot;
			BestEnemy = *It;
		}
	}

	return BestEnemy;
}

float UGrappleComponent::GetCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	// GetTimerRemaining devolve -1 sem timer ativo.
	return World ? FMath::Max(0.0f, World->GetTimerManager().GetTimerRemaining(CooldownTimer)) : 0.0f;
}

void UGrappleComponent::StartCooldown()
{
	UWorld* World = GetWorld();
	if (!World || GrappleCooldown <= 0.0f)
	{
		return;
	}

	// Timer do mundo: ignora o CustomTimeDilation do jogador.
	World->GetTimerManager().SetTimer(CooldownTimer, this, &UGrappleComponent::FinishCooldown, GrappleCooldown, false);
	OnCooldownStarted.Broadcast(GrappleCooldown);
}

void UGrappleComponent::FinishCooldown()
{
	OnCooldownEnded.Broadcast();
}

bool UGrappleComponent::TryGrapple()
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return false;
	}

	UChronosCombatComponent* Combat = OwnerCharacter->FindComponentByClass<UChronosCombatComponent>();
	if (IsOnCooldown()
		|| (Combat && (Combat->IsDead() || Combat->GetStamina() < GrappleStaminaCost)))
	{
		return false;
	}

	AChronosEnemyBase* Enemy = FindEnemyPullTarget();
	AActor* Point = FindBestGrappleTarget();
	const UChronosLockOnComponent* LockOn = OwnerCharacter->FindComponentByClass<UChronosLockOnComponent>();
	if (Enemy && Point && !(LockOn && LockOn->GetTarget() == Enemy) && GetAimDot(*Point) >= GetAimDot(*Enemy))
	{
		Enemy = nullptr;
	}

	AActor* Target = Enemy ? Enemy : Point;
	if (!Target)
	{
		return false;
	}

	const FVector OwnerLocation = OwnerCharacter->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();

	if (bDrawDebug)
	{
		if (UWorld* World = GetWorld())
		{
			DrawDebugLine(World, OwnerLocation, TargetLocation, FColor::Green, false, DebugDrawDuration, 0, 2.0f);
			DrawDebugSphere(World, TargetLocation, 35.0f, 12, FColor::Green, false, DebugDrawDuration, 0, 2.0f);
		}
	}

	if (Enemy)
	{
		if (!Enemy->StartPull(OwnerCharacter, EnemyPullStopDistance, EnemyPullSpeed, EnemyPullStunDuration))
		{
			return false;
		}
	}
	else
	{
		FVector LaunchVelocity = (TargetLocation - OwnerLocation).GetSafeNormal() * LaunchSpeed;
		LaunchVelocity.Z += VerticalBoost;
		// O dash sobrescreve a velocidade: sem cancelar, ele engoliria o lancamento.
		if (Combat)
		{
			Combat->StopDash();
		}
		OwnerCharacter->LaunchCharacter(LaunchVelocity, true, true);
	}

	if (Combat)
	{
		// So depois do sucesso; a stamina ja foi conferida acima.
		Combat->TrySpendStamina(GrappleStaminaCost);
		Combat->ResetAirDash();
	}
	StartCooldown();
	OnGrappleFired.Broadcast();
	return true;
}
