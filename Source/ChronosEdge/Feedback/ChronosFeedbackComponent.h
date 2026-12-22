#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Feedback/ChronosFeedbackCue.h"
#include "ChronosFeedbackComponent.generated.h"

class UCameraShakeBase;
class UNiagaraSystem;
class USoundBase;

/** Tremor de um momento de combate. Sem classe, usa o UChronosCameraShake procedural. */
USTRUCT(BlueprintType)
struct FChronosShakeSettings
{
	GENERATED_BODY()

	FChronosShakeSettings() = default;
	explicit FChronosShakeSettings(float InScale) : Scale(InScale) {}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake")
	TSubclassOf<UCameraShakeBase> ShakeClass;

	/** 0 desliga o tremor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake", meta = (ClampMin = "0.0"))
	float Scale = 1.0f;
};

/**
 * Game feel do jogador: ouve o combate, o Chronos e o gancho e toca tremor, som e efeito.
 * Todos os assets sao opcionais. Nada toca com o jogo pausado.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UChronosFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake")
	FChronosShakeSettings LightHitShake{ 0.5f };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake")
	FChronosShakeSettings HeavyHitShake{ 1.0f };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake")
	FChronosShakeSettings ParryShake{ 1.4f };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake")
	FChronosShakeSettings StaggerShake{ 1.2f };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Shake")
	FChronosShakeSettings DamagedShake{ 1.6f };

	/** Golpe leve conectado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> HitSound;

	/** Sem ele, o golpe pesado usa o HitSound. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> HeavyHitSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> PerfectParrySound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> PerfectDodgeSound;

	/** "Whoosh" de toda esquiva ou dash aereo que sai. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> DodgeSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> ChronosActivateSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> ChronosDeactivateSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio")
	TObjectPtr<USoundBase> GrappleSound;

	/** Pitch dos impactos com o Chronos ligado. 1 = sem mudanca. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Audio", meta = (ClampMin = "0.1", ClampMax = "2.0"))
	float ChronosImpactPitch = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|VFX")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|VFX")
	TObjectPtr<UNiagaraSystem> ParryEffect;

	/** Toca o que estiver configurado para o momento. Location e o ponto do impacto. */
	UFUNCTION(BlueprintCallable, Category = "Feedback")
	void PlayCue(EChronosFeedbackCue Cue, FVector Location);

	/** Quantas vezes o momento ja tocou (ignorados pela pausa nao contam). */
	int32 GetCueCount(EChronosFeedbackCue Cue) const { return CueCounts.FindRef(Cue); }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleChronosStateChanged(bool bChronosOn, float TimeScale);

	UFUNCTION()
	void HandleGrappleFired();

	void PlayShake(const FChronosShakeSettings& Settings) const;
	void PlayImpactSound(USoundBase* Sound, const FVector& Location) const;
	void SpawnImpactEffect(UNiagaraSystem* Effect, const FVector& Location) const;
	/** Fator de tempo do mundo (Chronos). O hitstop do jogador nao entra: deixaria o som quase parado. */
	float GetWorldTimeScale() const;

	TMap<EChronosFeedbackCue, int32> CueCounts;
};
