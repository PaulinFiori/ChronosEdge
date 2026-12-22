#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChronosAfterimage.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPoseableMeshComponent;
class USkeletalMeshComponent;

/**
 * Silhueta parada na pose que o jogador tinha ao esquivar (GDD 4.1), apagando ate se destruir.
 * Sem colisao e sem sombra. Fica no tempo do jogador (o Chronos nao a desacelera) e para na pausa.
 */
UCLASS(NotPlaceable)
class CHRONOSEDGE_API AChronosAfterimage : public AActor
{
	GENERATED_BODY()

public:
	AChronosAfterimage();

	/** Cria a silhueta da malha. Sem material ou sem malha nao cria nada e retorna nulo. */
	static AChronosAfterimage* Spawn(USkeletalMeshComponent* Source, UMaterialInterface* Material,
		const FLinearColor& Color, float Duration);

	/** Reinicia o fade com outra cor. ScaleGrowth infla a silhueta ate 1 + ScaleGrowth no fim. */
	void Restart(const FLinearColor& Color, float Duration, float ScaleGrowth);

	/** Copia da silhueta, na mesma pose, para um segundo pulso. */
	AChronosAfterimage* SpawnPulse(const FLinearColor& Color, float Duration, float ScaleGrowth) const;

	/** 1 = recem-criada, 0 = apagada. */
	float GetOpacity() const { return Opacity; }
	FLinearColor GetColor() const { return CurrentColor; }
	UPoseableMeshComponent* GetMesh() const { return Mesh; }

	virtual void Tick(float DeltaSeconds) override;

private:
	void SetUpMaterial(UMaterialInterface* Material);
	void Apply();

	UPROPERTY(VisibleAnywhere, Category = "Afterimage")
	TObjectPtr<UPoseableMeshComponent> Mesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MaterialInstance;

	FVector BaseScale = FVector::OneVector;
	FVector BasePivot = FVector::ZeroVector;
	FLinearColor CurrentColor = FLinearColor::White;
	float Lifetime = 0.35f;
	float Elapsed = 0.0f;
	float Growth = 0.0f;
	float Opacity = 1.0f;
};
