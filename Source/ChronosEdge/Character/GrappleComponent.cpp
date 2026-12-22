#include "Character/GrappleComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Combat/ChronosCombatComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FName GrapplePointTag(TEXT("GrapplePoint"));
	constexpr float DebugDrawDuration = 2.0f;
}

UGrappleComponent::UGrappleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

AActor* UGrappleComponent::FindBestGrappleTarget() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	APlayerCameraManager* CameraManager = nullptr;
	if (const APawn* OwnerPawn = Cast<APawn>(Owner))
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(OwnerPawn->GetController()))
		{
			CameraManager = PlayerController->PlayerCameraManager;
		}
	}
	if (!CameraManager)
	{
		CameraManager = UGameplayStatics::GetPlayerCameraManager(World, 0);
	}
	if (!CameraManager)
	{
		return nullptr;
	}

	TArray<AActor*> CandidateActors;
	UGameplayStatics::GetAllActorsWithTag(World, GrapplePointTag, CandidateActors);
	if (CandidateActors.IsEmpty())
	{
		return nullptr;
	}

	const FVector OwnerLocation = Owner->GetActorLocation();
	const FVector CameraLocation = CameraManager->GetCameraLocation();
	const FVector CameraForward = CameraManager->GetCameraRotation().Vector();

	const float GrappleRangeSq = FMath::Square(FMath::Max(0.0f, GrappleRange));
	const float ClampedMaxAngle = FMath::Clamp(MaxAimAngleDegrees, 0.0f, 180.0f);
	const float MinAimDot = FMath::Cos(FMath::DegreesToRadians(ClampedMaxAngle));

	AActor* BestTarget = nullptr;
	float BestAimDot = -2.0f;

	for (AActor* Candidate : CandidateActors)
	{
		if (!IsValid(Candidate) || Candidate == Owner)
		{
			continue;
		}

		const FVector TargetLocation = Candidate->GetActorLocation();
		if (FVector::DistSquared(OwnerLocation, TargetLocation) > GrappleRangeSq)
		{
			continue;
		}

		const FVector ToTargetDir = (TargetLocation - CameraLocation).GetSafeNormal();
		if (ToTargetDir.IsNearlyZero())
		{
			continue;
		}

		const float AimDot = FVector::DotProduct(CameraForward, ToTargetDir);
		if (AimDot < MinAimDot || AimDot <= BestAimDot)
		{
			continue;
		}

		if (bRequireLineOfSight)
		{
			FHitResult HitResult;
			FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GrappleLineOfSight), false, Owner);

			const bool bHit = World->LineTraceSingleByChannel(
				HitResult,
				CameraLocation,
				TargetLocation,
				ECC_Visibility,
				QueryParams
			);

			if (bHit && HitResult.GetActor() != Candidate)
			{
				if (bDrawDebug)
				{
					DrawDebugLine(World, CameraLocation, HitResult.ImpactPoint, FColor::Red, false, DebugDrawDuration, 0, 1.5f);
					DrawDebugSphere(World, HitResult.ImpactPoint, 16.0f, 8, FColor::Red, false, DebugDrawDuration, 0, 1.5f);
				}
				continue;
			}
		}

		BestAimDot = AimDot;
		BestTarget = Candidate;
	}

	return BestTarget;
}

bool UGrappleComponent::TryGrapple()
{
	// TODO (Vertical Slice): StaminaCost, GrappleCooldown e tag "Enemy"

	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return false;
	}

	AActor* BestTarget = FindBestGrappleTarget();
	if (!BestTarget)
	{
		return false;
	}

	const FVector OwnerLocation = OwnerCharacter->GetActorLocation();
	const FVector TargetLocation = BestTarget->GetActorLocation();
	const FVector Direction = (TargetLocation - OwnerLocation).GetSafeNormal();

	if (bDrawDebug)
	{
		if (UWorld* World = GetWorld())
		{
			DrawDebugLine(World, OwnerLocation, TargetLocation, FColor::Green, false, DebugDrawDuration, 0, 2.0f);
			DrawDebugSphere(World, TargetLocation, 35.0f, 12, FColor::Green, false, DebugDrawDuration, 0, 2.0f);
		}
	}

	FVector LaunchVelocity = Direction * LaunchSpeed;
	LaunchVelocity.Z += VerticalBoost;

	OwnerCharacter->LaunchCharacter(LaunchVelocity, true, true);

	if (UChronosCombatComponent* Combat = OwnerCharacter->FindComponentByClass<UChronosCombatComponent>())
	{
		Combat->ResetAirDash();
	}
	return true;
}
