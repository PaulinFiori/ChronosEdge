#include "Character/ChronosLockOnComponent.h"

#include "CollisionQueryParams.h"
#include "Combat/ChronosCombatComponent.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

UChronosLockOnComponent::UChronosLockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

AChronosEnemyBase* UChronosLockOnComponent::GetTarget() const
{
	return Target.Get();
}

TArray<AChronosEnemyBase*> UChronosLockOnComponent::FindCandidates(const AChronosEnemyBase* Excluded) const
{
	const APawn* Owner = Cast<APawn>(GetOwner());
	const AController* Controller = Owner ? Owner->GetController() : nullptr;
	if (!Controller)
	{
		return {};
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewForward = ViewRotation.Vector();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(MaxAimAngleDegrees, 0.0f, 180.0f)));

	const float RangeSq = FMath::Square(FMath::Max(0.0f, LockOnRange));
	TArray<AChronosEnemyBase*> Candidates;

	for (TActorIterator<AChronosEnemyBase> It(GetWorld()); It; ++It)
	{
		AChronosEnemyBase* Enemy = *It;
		if (Enemy->IsDead() || Enemy == Excluded)
		{
			continue;
		}

		const FVector Location = Enemy->GetActorLocation();
		const float DistSq = FVector::DistSquared(Owner->GetActorLocation(), Location);
		if (DistSq > RangeSq
			|| FVector::DotProduct(ViewForward, (Location - ViewLocation).GetSafeNormal()) < MinDot)
		{
			continue;
		}

		if (bRequireLineOfSight)
		{
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(ChronosLockOnSight), false, Owner);
			Params.AddIgnoredActor(Enemy);
			if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, Location, ECC_Visibility, Params))
			{
				continue;
			}
		}

		Candidates.Add(Enemy);
	}

	const FVector Origin = Owner->GetActorLocation();
	Candidates.Sort([Origin](const AChronosEnemyBase& A, const AChronosEnemyBase& B)
	{
		return FVector::DistSquared(Origin, A.GetActorLocation()) < FVector::DistSquared(Origin, B.GetActorLocation());
	});
	return Candidates;
}

void UChronosLockOnComponent::ToggleLockOn()
{
	if (bLocked)
	{
		Unlock();
		return;
	}

	const UChronosCombatComponent* Combat = GetOwner()->FindComponentByClass<UChronosCombatComponent>();
	if (Combat && Combat->IsDead())
	{
		return;
	}

	const TArray<AChronosEnemyBase*> Candidates = FindCandidates(nullptr);
	if (!Candidates.IsEmpty())
	{
		SetTarget(Candidates[0]);
	}
}

void UChronosLockOnComponent::SwitchTarget(bool bFarther)
{
	const AChronosEnemyBase* Current = Target.Get();
	if (!Current)
	{
		return;
	}

	const TArray<AChronosEnemyBase*> Others = FindCandidates(Current);
	if (Others.IsEmpty())
	{
		return;
	}

	const FVector Origin = GetOwner()->GetActorLocation();
	const float CurrentDistSq = FVector::DistSquared(Origin, Current->GetActorLocation());
	// Others vem ordenado: os FartherIndex primeiros estao mais perto que o atual.
	int32 FartherIndex = 0;
	while (FartherIndex < Others.Num()
		&& FVector::DistSquared(Origin, Others[FartherIndex]->GetActorLocation()) <= CurrentDistSq)
	{
		++FartherIndex;
	}

	const int32 Index = bFarther ? FartherIndex : FartherIndex - 1;
	SetTarget(Others[(Index + Others.Num()) % Others.Num()]);
}

void UChronosLockOnComponent::Unlock()
{
	SetTarget(nullptr);
}

void UChronosLockOnComponent::SetTarget(AChronosEnemyBase* NewTarget)
{
	// bLocked separa "sem alvo" de "o alvo travado acabou de ser destruido".
	if (!NewTarget && !bLocked)
	{
		return;
	}
	if (NewTarget && !bLocked)
	{
		StartControlOverride();
	}
	else if (!NewTarget)
	{
		StopControlOverride();
	}

	bLocked = NewTarget != nullptr;
	Target = NewTarget;
	OnLockOnTargetChanged.Broadcast(NewTarget);
}

void UChronosLockOnComponent::StartControlOverride()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}

	bSavedOrientToMovement = Character->GetCharacterMovement()->bOrientRotationToMovement;
	Character->GetCharacterMovement()->bOrientRotationToMovement = false;

	if (APlayerController* PlayerController = Cast<APlayerController>(Character->GetController()))
	{
		PlayerController->SetIgnoreLookInput(true);
		OverriddenController = PlayerController;
	}
}

void UChronosLockOnComponent::StopControlOverride()
{
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->bOrientRotationToMovement = bSavedOrientToMovement;
	}
	if (APlayerController* PlayerController = OverriddenController.Get())
	{
		// Contador da engine: desfaz so o bloqueio que este componente colocou.
		PlayerController->SetIgnoreLookInput(false);
	}
	OverriddenController.Reset();
}

void UChronosLockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bLocked)
	{
		UpdateCameraArm(DeltaTime); // ainda voltando
		return;
	}

	AChronosEnemyBase* Enemy = Target.Get();
	if (!Enemy || Enemy->IsDead()
		|| FVector::Dist(GetOwner()->GetActorLocation(), Enemy->GetActorLocation()) > LockOnBreakRange)
	{
		const TArray<AChronosEnemyBase*> Candidates =
			bAutoRetarget ? FindCandidates(Enemy) : TArray<AChronosEnemyBase*>();
		Enemy = Candidates.IsEmpty() ? nullptr : Candidates[0];
		SetTarget(Enemy);
	}

	if (Enemy)
	{
		RotateTowards(*Enemy, DeltaTime);
	}
	UpdateCameraArm(DeltaTime);
}

void UChronosLockOnComponent::UpdateCameraArm(float DeltaTime)
{
	const AChronosEnemyBase* Enemy = Target.Get();
	const bool bAerial = bLocked && Enemy && Enemy->bIsAerialTarget;

	USpringArmComponent* Arm = AdjustedArm.Get();
	if (!Arm)
	{
		// So toca no SpringArm a partir do primeiro alvo aereo, e larga quando volta ao normal.
		Arm = bAerial ? GetOwner()->FindComponentByClass<USpringArmComponent>() : nullptr;
		if (!Arm)
		{
			return;
		}
		AdjustedArm = Arm;
		BaseArmLength = Arm->TargetArmLength;
	}

	const float Goal = BaseArmLength + (bAerial ? AerialArmExtraLength : 0.0f);
	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, Goal, DeltaTime, ArmInterpSpeed);
	if (!bAerial && FMath::IsNearlyEqual(Arm->TargetArmLength, BaseArmLength, 0.5f))
	{
		Arm->TargetArmLength = BaseArmLength;
		AdjustedArm.Reset();
	}
}

void UChronosLockOnComponent::RotateTowards(const AActor& Enemy, float DeltaTime)
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	AController* Controller = Character ? Character->GetController() : nullptr;
	if (!Controller)
	{
		return;
	}

	const FVector ToEnemy = Enemy.GetActorLocation() - Character->GetActorLocation();
	const FRotator Control = Controller->GetControlRotation();
	// Alvo bem em cima ou embaixo nao tem yaw definido: mantem o atual.
	const float Yaw = ToEnemy.SizeSquared2D() > 1.0f ? ToEnemy.Rotation().Yaw : Control.Yaw;
	const float Pitch = FMath::Clamp(
		static_cast<float>(ToEnemy.Rotation().GetNormalized().Pitch) + CameraPitchOffset, MinCameraPitch, MaxCameraPitch);

	Controller->SetControlRotation(
		FMath::RInterpTo(Control, FRotator(Pitch, Yaw, 0.0f), DeltaTime, RotationInterpSpeed));
	Character->SetActorRotation(
		FMath::RInterpTo(Character->GetActorRotation(), FRotator(0.0f, Yaw, 0.0f), DeltaTime, RotationInterpSpeed));
}

void UChronosLockOnComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bLocked)
	{
		StopControlOverride();
		bLocked = false;
		Target.Reset();
	}
	if (USpringArmComponent* Arm = AdjustedArm.Get())
	{
		Arm->TargetArmLength = BaseArmLength;
		AdjustedArm.Reset();
	}
	Super::EndPlay(EndPlayReason);
}
