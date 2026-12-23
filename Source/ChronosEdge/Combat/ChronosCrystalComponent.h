#pragma once

#include "CoreMinimal.h"
#include "Combat/ChronosCrystalData.h"
#include "Components/ActorComponent.h"
#include "ChronosCrystalComponent.generated.h"

/**
 * Cristais encaixados no jogador: no maximo um por eixo, livres para tirar e por (GDD secao 6.2).
 * Comeca vazio; a Forja, que fara a troca, ainda nao existe.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UChronosCrystalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Encaixa o cristal, no lugar de outro do mesmo eixo. */
	UFUNCTION(BlueprintCallable, Category = "Crystal")
	void Equip(UChronosCrystalData* Crystal);

	UFUNCTION(BlueprintCallable, Category = "Crystal")
	void Unequip(EChronosCrystalType Type);

	/** Cristal do eixo, ou nulo. */
	UFUNCTION(BlueprintPure, Category = "Crystal")
	UChronosCrystalData* GetEquipped(EChronosCrystalType Type) const;

	float GetPerfectParryChronosBonus() const;
	int32 GetExtraAirDashes() const;
	/** Multiplicador de dano contra quem tem Escudo; 1 sem o cristal. */
	float GetShieldDamageMultiplier() const;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Crystal")
	TArray<TObjectPtr<UChronosCrystalData>> Equipped;
};
