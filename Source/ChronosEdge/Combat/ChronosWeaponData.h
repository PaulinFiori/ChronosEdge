#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ChronosWeaponData.generated.h"

class UAnimMontage;
class UStaticMesh;

/**
 * Uma arma (DA_Weapon_*). O GDD nao define numeros por arma: os padroes dos assets vem da
 * tabela 4.2 de Docs/combat_data_specs.md, dentro das faixas do GDD (secao 5.2).
 */
UCLASS(BlueprintType)
class CHRONOSEDGE_API UChronosWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName WeaponId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	/** A origem da malha fica na mao e a arma aponta para +Z. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> Mesh;

	/** Ajuste da malha em relacao ao socket da mao. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FTransform GripOffset;

	/** Um golpe por etapa do combo leve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Animation")
	TArray<TObjectPtr<UAnimMontage>> LightMontages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> HeavyMontage;

	/** Velocidade das montagens: so visual, o dano sai no aperto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.1"))
	float MontagePlayRate = 1.0f;

	/** Trecho inicial pulado (a preparacao), em segundos da animacao. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.0"))
	float MontageStartTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float LightDamage = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float HeavyDamage = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float LightPostureDamage = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float HeavyPostureDamage = 35.0f;

	/** Alcance a partir do centro do jogador, em cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float AttackRange = 200.0f;

	/** Intervalo minimo entre golpes leves, em segundos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.0"))
	float AttackCooldown = 0.22f;
};
