#include "Feedback/ChronosAfterimage.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FName ColorParameter(TEXT("Color"));
	const FName OpacityParameter(TEXT("Opacity"));

	AChronosAfterimage* SpawnEmpty(UWorld& World, const FTransform& Transform)
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World.SpawnActor<AChronosAfterimage>(AChronosAfterimage::StaticClass(), Transform, Params);
	}
}

AChronosAfterimage::AChronosAfterimage()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bReceivesDecals = false;
	RootComponent = Mesh;
	SetActorEnableCollision(false);
}

AChronosAfterimage* AChronosAfterimage::Spawn(USkeletalMeshComponent* Source, UMaterialInterface* Material,
	const FLinearColor& Color, float Duration)
{
	if (!Source || !Source->GetSkeletalMeshAsset() || !Material || !Source->GetWorld() || Duration <= 0.0f)
	{
		return nullptr;
	}

	AChronosAfterimage* Ghost = SpawnEmpty(*Source->GetWorld(), Source->GetComponentTransform());
	if (!Ghost)
	{
		return nullptr;
	}
	Ghost->Mesh->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
	Ghost->Mesh->CopyPoseFromSkeletalComponent(Source);
	Ghost->Mesh->RefreshBoneTransforms();
	Ghost->SetUpMaterial(Material);
	Ghost->Restart(Color, Duration, 0.0f);
	return Ghost;
}

AChronosAfterimage* AChronosAfterimage::SpawnPulse(const FLinearColor& Color, float Duration, float ScaleGrowth) const
{
	if (!MaterialInstance || !GetWorld())
	{
		return nullptr;
	}

	AChronosAfterimage* Pulse = SpawnEmpty(*GetWorld(), GetActorTransform());
	if (!Pulse)
	{
		return nullptr;
	}
	Pulse->Mesh->SetSkinnedAssetAndUpdate(Mesh->GetSkinnedAsset());
	Pulse->Mesh->BoneSpaceTransforms = Mesh->BoneSpaceTransforms;
	Pulse->Mesh->RefreshBoneTransforms();
	Pulse->SetUpMaterial(MaterialInstance->Parent);
	Pulse->Restart(Color, Duration, ScaleGrowth);
	return Pulse;
}

void AChronosAfterimage::SetUpMaterial(UMaterialInterface* Material)
{
	MaterialInstance = UMaterialInstanceDynamic::Create(Material, this);
	for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
	{
		Mesh->SetMaterial(Index, MaterialInstance);
	}
	BaseScale = GetActorScale3D();
	// Infla em torno do meio do corpo, nao dos pes.
	BasePivot = Mesh->Bounds.Origin - GetActorLocation();
}

void AChronosAfterimage::Restart(const FLinearColor& Color, float Duration, float ScaleGrowth)
{
	// Volta a escala e a posicao de origem antes de mudar o crescimento.
	Elapsed = 0.0f;
	Growth = 0.0f;
	Apply();

	CurrentColor = Color;
	Lifetime = FMath::Max(Duration, KINDA_SMALL_NUMBER);
	Growth = ScaleGrowth;
	Apply();
}

void AChronosAfterimage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// DeltaSeconds ja vem com o CustomTimeDilation do ator; na pausa nao ha tick.
	Elapsed += DeltaSeconds;
	if (Elapsed >= Lifetime)
	{
		Destroy();
		return;
	}
	Apply();
}

void AChronosAfterimage::Apply()
{
	const float Progress = FMath::Clamp(Elapsed / Lifetime, 0.0f, 1.0f);
	Opacity = 1.0f - Progress;

	const float PreviousFactor = BaseScale.IsNearlyZero() ? 1.0f : GetActorScale3D().Z / BaseScale.Z;
	const float Factor = 1.0f + Growth * Progress;
	if (!FMath::IsNearlyEqual(Factor, PreviousFactor))
	{
		SetActorLocation(GetActorLocation() + BasePivot * (PreviousFactor - Factor));
		SetActorScale3D(BaseScale * Factor);
	}

	if (MaterialInstance)
	{
		MaterialInstance->SetVectorParameterValue(ColorParameter, CurrentColor);
		MaterialInstance->SetScalarParameterValue(OpacityParameter, Opacity);
	}
}
