#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ChronosTimeSubsystem.generated.h"

/**
 * Ponto unico do fator de tempo dos atores afetados pelo Chronos (inimigos, projeteis e perigos).
 *
 * Atores afetados se registram aqui. O subsistema aplica CustomTimeDilation no ator (e no
 * controller, se for um Pawn) e notifica quem implementa a interface Blueprint BPI_TimeAffected.
 * Timers e cooldowns de IA devem escalar pelo valor de GetTimeScaleFor, pois o timer global
 * do mundo ignora CustomTimeDilation.
 */
UCLASS()
class CHRONOSEDGE_API UChronosTimeSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Registra um ator afetado. O fator atual e aplicado na hora (cobre spawns durante o Chronos). */
	UFUNCTION(BlueprintCallable, Category = "Chronos|Time")
	void RegisterActor(AActor* Actor);

	/** Remove o ator e devolve o tempo dele ao normal. */
	UFUNCTION(BlueprintCallable, Category = "Chronos|Time")
	void UnregisterActor(AActor* Actor);

	/** Define o fator de todos os atores registrados. Chamado pelo UChronosComponent. */
	void SetAffectedTimeScale(float NewTimeScale);

	/** Fator atual dos atores afetados (1.0 = tempo normal). */
	UFUNCTION(BlueprintPure, Category = "Chronos|Time")
	float GetAffectedTimeScale() const { return AffectedTimeScale; }

	/** Fator de tempo de um ator: o fator atual se estiver registrado, senao 1.0. */
	UFUNCTION(BlueprintPure, Category = "Chronos|Time")
	float GetTimeScaleFor(const AActor* Actor) const;

private:
	void ApplyTimeScale(AActor& Actor, float TimeScale) const;

	TSet<TWeakObjectPtr<AActor>> AffectedActors;
	float AffectedTimeScale = 1.0f;
};
