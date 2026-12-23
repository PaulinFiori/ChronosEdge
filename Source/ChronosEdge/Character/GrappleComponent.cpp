#include "Character/GrappleComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Character/ChronosLockOnComponent.h"
#include "CollisionQueryParams.h"
#include "Combat/ChronosCombatComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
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

const FName UGrappleComponent::PullSourceName(TEXT("ChronosGrapplePull"));

UGrappleComponent::UGrappleComponent()
{
	// So liga enquanto a arma aparece; depois da animacao, para a mao nao ficar um quadro atras.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	GunMesh = FSoftObjectPath(TEXT("/Game/ChronosEdge/Character/Grapple/SM_ArmaGancho.SM_ArmaGancho"));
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

bool UGrappleComponent::HasLineOfSight(const FVector& From, const AActor& Target, bool bDraw) const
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

	if (bDraw && bDrawDebug)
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
	return FindPoint(GrappleRange, true);
}

AActor* UGrappleComponent::FindPoint(float Range, bool bDraw) const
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
	const float GrappleRangeSq = FMath::Square(FMath::Max(0.0f, Range));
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
		if (AimDot < MinAimDot || AimDot <= BestAimDot || !HasLineOfSight(CameraLocation, *Candidate, bDraw))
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
	return FindEnemy(true);
}

AChronosEnemyBase* UGrappleComponent::FindEnemy(bool bDraw) const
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
			&& HasLineOfSight(CameraLocation, Enemy, bDraw);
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

	AActor* Target = SelectTarget(true);
	if (!Target)
	{
		return false;
	}
	AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(Target);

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
		// Um dash em andamento (ou a puxada anterior) sai antes da nova.
		if (Combat)
		{
			Combat->StopDash();
		}
		PullOwnerTo(*OwnerCharacter, *Target);
	}

	if (Combat)
	{
		// So depois do sucesso; a stamina ja foi conferida acima.
		Combat->TrySpendStamina(GrappleStaminaCost);
		Combat->ResetAirDash();
	}
	StartCooldown();
	ShowGun(*Target);
	OnGrappleFired.Broadcast();
	return true;
}

AActor* UGrappleComponent::SelectTarget(bool bDraw) const
{
	AChronosEnemyBase* Enemy = FindEnemy(bDraw);
	AActor* Point = FindPoint(GrappleRange, bDraw);
	const AActor* Owner = GetOwner();
	const UChronosLockOnComponent* LockOn = Owner ? Owner->FindComponentByClass<UChronosLockOnComponent>() : nullptr;
	if (Enemy && Point && !(LockOn && LockOn->GetTarget() == Enemy) && GetAimDot(*Point) >= GetAimDot(*Enemy))
	{
		Enemy = nullptr;
	}
	return Enemy ? Enemy : Point;
}

EChronosGrappleAim UGrappleComponent::GetAim(AActor*& OutTarget) const
{
	OutTarget = nullptr;
	const AActor* Owner = GetOwner();
	const UChronosCombatComponent* Combat = Owner ? Owner->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	if (!Owner || (Combat && Combat->IsDead()))
	{
		return EChronosGrappleAim::None;
	}

	OutTarget = SelectTarget(false);
	if (OutTarget)
	{
		return IsOnCooldown() || (Combat && Combat->GetStamina() < GrappleStaminaCost)
			? EChronosGrappleAim::NotReady : EChronosGrappleAim::Ready;
	}

	// Alem do alcance so vale avisar ate o triplo dele.
	OutTarget = FindPoint(GrappleRange * 3.0f, false);
	return OutTarget ? EChronosGrappleAim::OutOfRange : EChronosGrappleAim::None;
}

void UGrappleComponent::PullOwnerTo(ACharacter& Character, AActor& Anchor) const
{
	UCharacterMovementComponent* Movement = Character.GetCharacterMovement();
	Movement->RemoveRootMotionSource(PullSourceName);
	// O ponto e um marcador: sem isto a capsula parava (ou ficava em pe) na esfera dele.
	Character.GetCapsuleComponent()->IgnoreActorWhenMoving(&Anchor, true);
	// Andando, o CharacterMovement ignora o eixo Z do root motion.
	Movement->SetMovementMode(MOVE_Falling);

	const FVector Start = Character.GetActorLocation();
	const FVector End = Anchor.GetActorLocation();
	const TSharedPtr<FRootMotionSource_MoveToForce> Pull = MakeShared<FRootMotionSource_MoveToForce>();
	Pull->InstanceName = PullSourceName;
	Pull->AccumulateMode = ERootMotionAccumulateMode::Override;
	Pull->Priority = 400;
	Pull->StartLocation = Start;
	Pull->TargetLocation = End;
	Pull->Duration = FMath::Max(0.05f, FVector::Dist(Start, End) / FMath::Max(1.0f, LaunchSpeed));
	// Solta parado: o jogador cai do ponto, sem passar da plataforma.
	Pull->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Pull->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	Movement->ApplyRootMotionSource(Pull);
}

bool UGrappleComponent::IsPulling() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return false;
	}
	// A remocao so e efetivada no proximo movimento; ate la a fonte fica marcada.
	const TSharedPtr<FRootMotionSource> Pull = Character->GetCharacterMovement()->GetRootMotionSource(PullSourceName);
	return Pull.IsValid() && !Pull->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval);
}

void UGrappleComponent::BeginPlay()
{
	Super::BeginPlay();
	CreateGun();
	CreateCable();
}

void UGrappleComponent::CreateGun()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UStaticMesh* Mesh = GunMesh.LoadSynchronous();
	if (Gun || !Character || !Mesh || !Character->GetMesh()->DoesSocketExist(GunBone))
	{
		return;
	}

	Gun = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("GrappleGun"));
	Gun->SetStaticMesh(Mesh);
	Gun->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Gun->SetCanEverAffectNavigation(false);
	// Posicao e rotacao vem do AimGun: a arma aponta para o alvo, nao segue o giro do pulso.
	Gun->SetUsingAbsoluteLocation(true);
	Gun->SetUsingAbsoluteRotation(true);
	Gun->SetUsingAbsoluteScale(true);
	Gun->SetupAttachment(Character->GetRootComponent());
	Gun->RegisterComponent();
	Gun->SetHiddenInGame(true);
}

void UGrappleComponent::CreateCable()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cable || !Character || !Cylinder)
	{
		return;
	}

	Cable = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("GrappleCable"));
	Cable->SetStaticMesh(Cylinder);
	// Mesmo ciano do nucleo da argola, para o cabo aparecer contra o ceu.
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Game/ChronosEdge/Character/Grapple/M_AncoraBrilho.M_AncoraBrilho")))
	{
		Cable->SetMaterial(0, Material);
	}
	Cable->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Cable->SetCanEverAffectNavigation(false);
	Cable->SetCastShadow(false);
	Cable->SetUsingAbsoluteLocation(true);
	Cable->SetUsingAbsoluteRotation(true);
	Cable->SetUsingAbsoluteScale(true);
	Cable->SetupAttachment(Character->GetRootComponent());
	Cable->RegisterComponent();
	Cable->SetHiddenInGame(true);
}

void UGrappleComponent::UpdateCable(const AActor& Target)
{
	if (!Cable)
	{
		return;
	}

	const AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(&Target);
	const bool bPulling = Enemy ? Enemy->IsBeingPulled() : IsPulling();
	Cable->SetHiddenInGame(!bPulling);
	if (!bPulling)
	{
		return;
	}

	const FVector Start = Gun
		? Gun->GetComponentTransform().TransformPosition(GunMuzzlePoint)
		: GetOwner()->GetActorLocation();
	const FVector ToTarget = Target.GetActorLocation() - Start;
	// O cilindro da Engine mede 100 cm de diametro e de altura, com o eixo em Z.
	Cable->SetWorldScale3D(FVector(CableThickness, CableThickness, ToTarget.Size()) / 100.0f);
	Cable->SetWorldLocationAndRotation(Start + ToTarget * 0.5f, FRotationMatrix::MakeFromZ(ToTarget).ToQuat());
}

void UGrappleComponent::ShowGun(const AActor& Target)
{
	GunTarget = &Target;
	GunTimeLeft = GunMinVisibleTime;
	if (Gun)
	{
		Gun->SetHiddenInGame(false);
	}
	SetComponentTickEnabled(true);
	AimGun();
}

void UGrappleComponent::AimGun()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const AActor* Target = GunTarget.Get();
	if (!Character || !Target)
	{
		return;
	}
	if (!Gun)
	{
		UpdateCable(*Target);
		return;
	}

	const FVector Hand = Character->GetMesh()->GetSocketLocation(GunBone);
	const FQuat Rotation = (Target->GetActorLocation() - Hand).ToOrientationQuat() * GunMeshRotation.Quaternion();
	Gun->SetWorldScale3D(FVector(GunScale));
	Gun->SetWorldLocationAndRotation(Hand - Rotation.RotateVector(GunGripPoint * GunScale), Rotation);
	UpdateCable(*Target);
}

void UGrappleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	GunTimeLeft -= DeltaTime;
	const UChronosCombatComponent* Combat = GetOwner()->FindComponentByClass<UChronosCombatComponent>();
	if ((GunTimeLeft <= 0.0f && !IsPulling()) || !GunTarget.IsValid() || (Combat && Combat->IsDead()))
	{
		if (Gun)
		{
			Gun->SetHiddenInGame(true);
		}
		if (Cable)
		{
			Cable->SetHiddenInGame(true);
		}
		SetComponentTickEnabled(false);
		return;
	}
	AimGun();
}
