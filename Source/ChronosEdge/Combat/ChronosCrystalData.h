#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ChronosCrystalData.generated.h"

class UStaticMesh;

/** Eixo do cristal modificador (GDD secao 6.2). */
UENUM(BlueprintType)
enum class EChronosCrystalType : uint8
{
	Temporal	UMETA(DisplayName = "Temporal (Azul)"),
	Kinetic		UMETA(DisplayName = "Cinetico (Branco)"),
	Rupture		UMETA(DisplayName = "Ruptura (Vermelho)")
};

/** Um cristal modificador (DA_Crystal_*). Cada asset preenche so o efeito do seu eixo. */
UCLASS(BlueprintType)
class CHRONOSEDGE_API UChronosCrystalData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crystal")
	EChronosCrystalType Type = EChronosCrystalType::Temporal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crystal")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crystal")
	TObjectPtr<UStaticMesh> Mesh;

	/** Temporal: Chronos a mais no parry perfeito. O GDD nao define o numero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crystal|Effect", meta = (ClampMin = "0.0"))
	float PerfectParryChronosBonus = 0.0f;

	/** Cinetico: dashes aereos a mais por salto (GDD: +1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crystal|Effect", meta = (ClampMin = "0"))
	int32 ExtraAirDashes = 0;

	/** Ruptura: fracao de dano a mais contra inimigos com Escudo (0.25 = +25%). O GDD nao define o numero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crystal|Effect", meta = (ClampMin = "0.0"))
	float ShieldDamageBonus = 0.0f;
};
