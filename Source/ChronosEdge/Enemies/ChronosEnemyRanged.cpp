#include "Enemies/ChronosEnemyRanged.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/ChronosProjectile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Folga acima do PreferredRange para nao ficar ajustando a cada passo do jogador. */
	constexpr float RangeSlack = 50.0f;

	/** Distancia a frente do centro onde o projetil nasce, em cm. */
	constexpr float MuzzleOffset = 60.0f;
}

AChronosEnemyRanged::AChronosEnemyRanged()
{
	DisplayName = FText::FromString(TEXT("Atirador"));
	MaxHealth = 80.0f;
	AttackDamage = 15.0f;
	AttackRange = 900.0f;
	ProjectileClass = AChronosProjectile::StaticClass();

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
		TEXT("/Engine/EngineDebugMaterials/DebugMeshMaterial.DebugMeshMaterial"));

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(GetCapsuleComponent());
	PlaceholderBody->SetStaticMesh(CylinderMesh.Object);
	PlaceholderBody->SetMaterial(0, Material.Object);
	PlaceholderBody->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.7f));
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderBody->SetCanEverAffectNavigation(false);
}

void AChronosEnemyRanged::BeginPlay()
{
	Super::BeginPlay();

	if (GetMesh()->GetSkeletalMeshAsset())
	{
		PlaceholderBody->SetVisibility(false);
	}
	else if (UMaterialInstanceDynamic* Dynamic = PlaceholderBody->CreateDynamicMaterialInstance(0))
	{
		Dynamic->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.15f, 0.25f, 0.8f, 1.0f));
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
	if (!Target || !ProjectileClass)
	{
		return;
	}

	FaceTarget(*Target);

	// Mira onde o alvo esta agora: o projetil nao persegue, entao da para sair da frente.
	const FVector Muzzle = GetActorLocation() + GetActorForwardVector() * MuzzleOffset;
	const FRotator Aim = (Target->GetActorLocation() - Muzzle).Rotation();

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AChronosProjectile* Projectile = GetWorld()->SpawnActor<AChronosProjectile>(ProjectileClass, Muzzle, Aim, Params))
	{
		Projectile->Damage = AttackDamage;
	}
}
