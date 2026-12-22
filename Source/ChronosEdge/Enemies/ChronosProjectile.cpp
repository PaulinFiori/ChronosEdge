#include "Enemies/ChronosProjectile.h"

#include "Chronos/ChronosTimeSubsystem.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AChronosProjectile::AChronosProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	// A colisao e resolvida por varredura no Tick; a esfera so define o raio.
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(15.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Collision->SetCanEverAffectNavigation(false);
	RootComponent = Collision;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
		TEXT("/Engine/EngineDebugMaterials/DebugMeshMaterial.DebugMeshMaterial"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetStaticMesh(SphereMesh.Object);
	Mesh->SetMaterial(0, Material.Object);
	Mesh->SetRelativeScale3D(FVector(0.3f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
}

AChronosProjectile* AChronosProjectile::FireAt(AActor& Shooter, TSubclassOf<AChronosProjectile> ProjectileClass,
	const AActor& Target, float Damage)
{
	if (!ProjectileClass)
	{
		return nullptr;
	}

	/** Distancia a frente do centro onde o projetil nasce, em cm. */
	constexpr float MuzzleOffset = 60.0f;
	const FVector Muzzle = Shooter.GetActorLocation() + Shooter.GetActorForwardVector() * MuzzleOffset;
	const FRotator Aim = (Target.GetActorLocation() - Muzzle).Rotation();

	FActorSpawnParameters Params;
	Params.Owner = &Shooter;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AChronosProjectile* Projectile = Shooter.GetWorld()->SpawnActor<AChronosProjectile>(ProjectileClass, Muzzle, Aim, Params);
	if (Projectile)
	{
		Projectile->Damage = Damage;
	}
	return Projectile;
}

void AChronosProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Dynamic = Mesh->CreateDynamicMaterialInstance(0))
	{
		Dynamic->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.1f, 0.05f, 1.0f));
	}

	if (UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>())
	{
		TimeSubsystem->RegisterActor(this);
	}
}

void AChronosProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>())
	{
		TimeSubsystem->UnregisterActor(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AChronosProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// DeltaSeconds ja vem multiplicado pelo CustomTimeDilation do ator.
	FlightTime += DeltaSeconds;

	const FVector Start = GetActorLocation();
	const FVector End = Start + GetActorForwardVector() * Speed * DeltaSeconds;

	// O dash pode ter tirado o jogador da linha: passar pela origem da esquiva ainda conta.
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	ACharacter* Player = PlayerController ? PlayerController->GetPawn<ACharacter>() : nullptr;
	UChronosCombatComponent* PlayerCombat = Player ? Player->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	FVector Afterimage;
	if (PlayerCombat && DodgedBy.Get() != Player && PlayerCombat->GetDodgeAfterimage(Afterimage))
	{
		const FVector Offset = FMath::ClosestPointOnSegment(Afterimage, Start, End) - Afterimage;
		const float Radius = Collision->GetScaledSphereRadius();
		const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
		if (Offset.Size2D() <= Capsule->GetScaledCapsuleRadius() + Radius
			&& FMath::Abs(Offset.Z) <= Capsule->GetScaledCapsuleHalfHeight() + Radius
			&& PlayerCombat->ReceiveHit(Damage, Cast<AChronosEnemyBase>(GetOwner()), false) == EChronosHitResult::PerfectDodged)
		{
			DodgedBy = Player;
		}
	}

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChronosProjectile), false, this);
	Params.AddIgnoredActor(GetOwner());
	Params.AddIgnoredActor(DodgedBy.Get());

	TArray<FHitResult> Hits; // do mais proximo ao mais distante
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects,
		FCollisionShape::MakeSphere(Collision->GetScaledSphereRadius()), Params);

	for (const FHitResult& Hit : Hits)
	{
		AActor* Other = Hit.GetActor();
		if (Other && (Other->IsA<AChronosEnemyBase>() || Other->IsA<AChronosProjectile>() || Other == DodgedBy.Get()))
		{
			continue;
		}

		if (UChronosCombatComponent* Combat = Other ? Other->FindComponentByClass<UChronosCombatComponent>() : nullptr)
		{
			AChronosEnemyBase* Shooter = Cast<AChronosEnemyBase>(GetOwner());
			if (Combat->ReceiveHit(Damage, Shooter, false) == EChronosHitResult::PerfectDodged)
			{
				DodgedBy = Other;
				continue;
			}
			Destroy();
			return;
		}

		// Cenario: so o que bloqueia atores dinamicos (volumes de gatilho nao contam).
		const UPrimitiveComponent* Component = Hit.GetComponent();
		if (Component && Component->GetCollisionResponseToChannel(ECC_WorldDynamic) == ECR_Block)
		{
			Destroy();
			return;
		}
	}

	SetActorLocation(End);
	if (FlightTime >= MaxFlightTime)
	{
		Destroy();
	}
}
