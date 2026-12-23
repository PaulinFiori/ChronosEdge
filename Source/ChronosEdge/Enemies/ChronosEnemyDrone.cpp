#include "Enemies/ChronosEnemyDrone.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Enemies/ChronosEnemyAIController.h"
#include "Enemies/ChronosProjectile.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Folga acima do PreferredRange para nao ficar ajustando a cada passo do jogador. */
	constexpr float DroneRangeSlack = 50.0f;

	/** Quanto abaixo do Drone ainda se procura chao, em cm. */
	constexpr float GroundSearchDepth = 3000.0f;

	/** Desnivel a partir do qual vale puxar um Drone que esta quase em cima do jogador, em cm. */
	constexpr float PullMinimumHeight = 80.0f;

	/** Eixos dos rotores no espaco da SM_Drone_Corpo, em cm (medidos no modelo). */
	const FVector RotorOffsets[] = {
		{ 36.6, -37.5, 11.8 }, { 36.6, 37.5, 11.8 }, { -36.6, -37.5, 11.8 }, { -36.6, 37.5, 11.8 }
	};
}

AChronosEnemyDrone::AChronosEnemyDrone()
{
	DisplayName = FText::FromString(TEXT("Drone"));
	MaxHealth = 60.0f;
	AttackDamage = 12.0f;
	AttackRange = 900.0f;
	AttackInterval = 2.5f;
	bIsAerialTarget = true;
	ProjectileClass = AChronosProjectile::StaticClass();

	GetCapsuleComponent()->InitCapsuleSize(45.0f, 45.0f);
	GetOverheadComponent()->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->DefaultLandMovementMode = MOVE_Flying;
	Movement->bOrientRotationToMovement = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/ChronosEdge/Enemies/Drone/SM_Drone_Corpo"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PropellerMesh(TEXT("/Game/ChronosEdge/Enemies/Drone/SM_Drone_Helice"));

	const auto SetupVisual = [](UStaticMeshComponent& Mesh, USceneComponent* Parent, UStaticMesh* Asset)
	{
		Mesh.SetupAttachment(Parent);
		Mesh.SetStaticMesh(Asset);
		Mesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh.SetCanEverAffectNavigation(false);
	};

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	SetupVisual(*Body, GetCapsuleComponent(), BodyMesh.Object);

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RotorOffsets); ++Index)
	{
		UStaticMeshComponent* Propeller = CreateDefaultSubobject<UStaticMeshComponent>(
			*FString::Printf(TEXT("Propeller%d"), Index));
		SetupVisual(*Propeller, Body, PropellerMesh.Object);
		Propeller->SetRelativeLocation(RotorOffsets[Index]);
		// Os rotores de um lado sao a meia-volta dos do outro.
		Propeller->SetRelativeRotation(FRotator(0.0f, RotorOffsets[Index].Y > 0.0 ? 180.0f : 0.0f, 0.0f));
		Propellers.Add(Propeller);
	}
}

void AChronosEnemyDrone::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);

	if (GetMesh()->GetSkeletalMeshAsset())
	{
		Body->SetVisibility(false, true);
	}
}

void AChronosEnemyDrone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		return;
	}

	// DeltaSeconds ja vem com o CustomTimeDilation do Drone.
	const float Angle = PropellerSpinSpeed * DeltaSeconds;
	for (int32 Index = 0; Index < Propellers.Num(); ++Index)
	{
		// Vizinhos giram em sentidos opostos, como num quadricoptero.
		const bool bClockwise = (RotorOffsets[Index].X > 0.0) == (RotorOffsets[Index].Y > 0.0);
		Propellers[Index]->AddLocalRotation(FRotator(0.0f, bClockwise ? Angle : -Angle, 0.0f));
	}
}

bool AChronosEnemyDrone::FindGroundHeight(float& OutHeight) const
{
	const FVector Start = GetActorLocation();
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(ChronosDroneGround), false, this);
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Start, Start - FVector(0.0f, 0.0f, GroundSearchDepth),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return false;
	}
	OutHeight = Hit.ImpactPoint.Z;
	return true;
}

void AChronosEnemyDrone::UpdateLocomotion(float ScaledDelta)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Movement->MovementMode != MOVE_Flying)
	{
		return; // movimento desativado
	}

	const AChronosEnemyAIController* AIController = Cast<AChronosEnemyAIController>(GetController());
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const ACharacter* Player = PlayerController ? Cast<ACharacter>(PlayerController->GetPawn()) : nullptr;
	const bool bChasing = AIController && AIController->IsChasing() && Player;

	const FVector Location = GetActorLocation();
	FVector Goal = bChasing ? Location : FVector(HomeLocation.X, HomeLocation.Y, Location.Z);
	float Ground = 0.0f;
	const bool bHasGround = FindGroundHeight(Ground);

	if (bChasing)
	{
		if (!PlayerFloorHeight.IsSet() || !Player->GetCharacterMovement()->IsFalling())
		{
			PlayerFloorHeight = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		}
		Goal.Z = (bHasGround ? FMath::Max(Ground, PlayerFloorHeight.GetValue()) : PlayerFloorHeight.GetValue())
			+ HoverHeight;

		const FVector FromPlayer = Location - Player->GetActorLocation();
		const float Distance = FromPlayer.Size2D();
		if (Distance < RetreatRange)
		{
			bIsRetreating = true;
		}
		else if (Distance >= PreferredRange - DroneRangeSlack)
		{
			bIsRetreating = false;
		}
		if (bIsRetreating || Distance > PreferredRange + DroneRangeSlack)
		{
			FVector Away = FromPlayer.GetSafeNormal2D();
			if (Away.IsNearlyZero())
			{
				Away = -GetActorForwardVector();
			}
			const FVector Spot = Player->GetActorLocation() + Away * PreferredRange;
			Goal.X = Spot.X;
			Goal.Y = Spot.Y;
		}
		FaceTarget(*Player);
	}
	else
	{
		PlayerFloorHeight.Reset();
		bIsRetreating = false;
		Goal.Z = bHasGround ? Ground + HoverHeight : HomeLocation.Z;
	}

	FVector Delta = (Goal - Location).GetClampedToMaxSize2D(FlySpeed * ScaledDelta);
	Delta.Z = FMath::Clamp(Goal.Z - Location.Z, -ClimbSpeed * ScaledDelta, ClimbSpeed * ScaledDelta);
	if (Delta.IsNearlyZero())
	{
		return;
	}

	FHitResult Hit;
	Movement->SafeMoveUpdatedComponent(Delta, GetActorQuat(), true, Hit);
	if (Hit.IsValidBlockingHit())
	{
		// Publico so na classe base.
		UMovementComponent* Slider = Movement;
		Slider->SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
	}
}

void AChronosEnemyDrone::ResolveAttack(AActor* Target)
{
	if (!Target)
	{
		return;
	}

	FaceTarget(*Target);
	AChronosProjectile::FireAt(*this, ProjectileClass, *Target, AttackDamage);
}

bool AChronosEnemyDrone::CanBePulledFrom(const AActor& Puller, float StopDistance, float MinTravel) const
{
	return Super::CanBePulledFrom(Puller, StopDistance, MinTravel)
		|| GetActorLocation().Z - Puller.GetActorLocation().Z > PullMinimumHeight;
}

bool AChronosEnemyDrone::FindPullDestination(const AActor& Puller, const FVector& Desired, FVector& OutDestination) const
{
	// Voa: nao precisa de NavMesh, e vem na altura de quem puxou, mesmo que ele esteja no ar.
	OutDestination = FVector(Desired.X, Desired.Y, Puller.GetActorLocation().Z);
	return true;
}

void AChronosEnemyDrone::OnPullFinished()
{
	ApplyStagger(PulledStaggerDuration);
}

void AChronosEnemyDrone::HandleDeath()
{
	// Fica so o bastante para cair: o Tick morto nao atualiza mais o widget.
	GetOverheadComponent()->SetVisibility(false);
	DetachFromControllerPendingDestroy();

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bRunPhysicsWithNoController = true;
	Movement->SetMovementMode(MOVE_Falling);
	SetLifeSpan(DeathFallDuration);
}
