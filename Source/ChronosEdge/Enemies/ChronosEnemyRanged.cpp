#include "Enemies/ChronosEnemyRanged.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/ChronosProjectile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Folga acima do PreferredRange para nao ficar ajustando a cada passo do jogador. */
	constexpr float RangeSlack = 50.0f;
}

AChronosEnemyRanged::AChronosEnemyRanged()
{
	DisplayName = FText::FromString(TEXT("Atirador"));
	MaxHealth = 80.0f;
	AttackDamage = 15.0f;
	AttackRange = 900.0f;
	ProjectileClass = AChronosProjectile::StaticClass();

	GetCapsuleComponent()->InitCapsuleSize(50.0f, 88.0f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Closed(TEXT("/Game/LowerSector_Mod/Models/Bot/SM_Bottington"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Open(TEXT("/Game/LowerSector_Mod/Models/Bot/SM_Bottington2"));
	ClosedMesh = Closed.Object;
	FiringMesh = Open.Object;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetStaticMesh(ClosedMesh);
	Body->SetRelativeScale3D(FVector(BodyScale));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
	if (ClosedMesh)
	{
		// A frente da malha e o +Y dela.
		const FRotator Facing(0.0f, -90.0f, 0.0f);
		Body->SetRelativeRotation(Facing);
		// Centrado na capsula, com os pes na base dela, qualquer que seja o pivo da malha.
		const FBox Bounds = ClosedMesh->GetBoundingBox();
		const FVector Center = Facing.RotateVector(Bounds.GetCenter() * BodyScale);
		Body->SetRelativeLocation(FVector(-Center.X, -Center.Y,
			-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - Bounds.Min.Z * BodyScale));
	}
}

void AChronosEnemyRanged::BeginPlay()
{
	Super::BeginPlay();

	if (GetMesh()->GetSkeletalMeshAsset())
	{
		Body->SetVisibility(false);
	}
}

void AChronosEnemyRanged::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UStaticMesh* Wanted = IsAttacking() ? FiringMesh : ClosedMesh;
	if (!IsDead() && Wanted && Body->GetStaticMesh() != Wanted)
	{
		Body->SetStaticMesh(Wanted);
	}
}

bool AChronosEnemyRanged::GetEngagementDestination(const AActor& Target, FVector& OutDestination)
{
	const FVector FromTarget = GetActorLocation() - Target.GetActorLocation();
	const float Distance = FromTarget.Size();
	if (Distance < RetreatRange)
	{
		bIsRetreating = true;
	}
	else if (Distance >= PreferredRange - RangeSlack)
	{
		bIsRetreating = false;
	}

	if (!bIsRetreating && Distance <= PreferredRange + RangeSlack)
	{
		return false;
	}

	// Ponto a PreferredRange do alvo, no lado em que o inimigo esta: aproxima ou recua.
	FVector Away = FromTarget.GetSafeNormal2D();
	if (Away.IsNearlyZero())
	{
		Away = -GetActorForwardVector();
	}
	OutDestination = Target.GetActorLocation() + Away * PreferredRange;
	OutDestination.Z = GetActorLocation().Z;
	return true;
}

void AChronosEnemyRanged::ResolveAttack(AActor* Target)
{
	if (!Target)
	{
		return;
	}

	// Mira onde o alvo esta agora: o projetil nao persegue, entao da para sair da frente.
	FaceTarget(*Target);
	AChronosProjectile::FireAt(*this, ProjectileClass, *Target, AttackDamage);
}
