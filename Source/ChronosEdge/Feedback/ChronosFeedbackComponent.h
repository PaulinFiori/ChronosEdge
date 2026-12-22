#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Feedback/ChronosFeedbackCue.h"
#include "ChronosFeedbackComponent.generated.h"

class AChronosAfterimage;
class UCameraShakeBase;
class UMaterialInterface;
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
 * Game feel do jogador: ouve o combate, o Chronos e o gancho e toca tremor, som, efeito
 * e o rastro visual da esquiva.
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

	/** M_ChronosAfterimage (parametros Color e Opacity). Sem ele, nao ha rastro visual. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Afterimage")
	TObjectPtr<UMaterialInterface> AfterimageMaterial;

	/** Cor emissiva do rastro; valores acima de 1 aumentam o brilho. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Afterimage")
	FLinearColor AfterimageColor{ 0.15f, 0.7f, 2.0f };

	/** Fade do rastro, em segundos do jogador. 0 desliga. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Afterimage", meta = (ClampMin = "0.0"))
	float AfterimageDuration = 0.35f;

	/** Cor do rastro e do pulso quando a esquiva vira Perfeita. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Afterimage")
	FLinearColor PerfectAfterimageColor{ 6.0f, 3.5f, 0.6f };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Afterimage", meta = (ClampMin = "0.0"))
	float PerfectAfterimageDuration = 0.45f;

	/** Quanto o segundo pulso da Esquiva Perfeita infla (0.25 = ate 125%). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback|Afterimage", meta = (ClampMin = "0.0"))
	float PerfectPulseGrowth = 0.25f;

	/** Toca o que estiver configurado para o momento. Location e o ponto do impacto. */
	UFUNCTION(BlueprintCallable, Category = "Feedback")
	void PlayCue(EChronosFeedbackCue Cue, FVector Location);

	/** Quantas vezes o momento ja tocou (ignorados pela pausa nao contam). */
	int32 GetCueCount(EChronosFeedbackCue Cue) const { return CueCounts.FindRef(Cue); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleChronosStateChanged(bool bChronosOn, float TimeScale);

	UFUNCTION()
	void HandleGrappleFired();

	UFUNCTION()
	void HandlePlayerDied();

	void SpawnDodgeAfterimage();
	/** Realca o rastro da ultima esquiva no chao e solta o segundo pulso, uma vez por esquiva. */
	void HighlightPerfectDodge();
	void ClearAfterimages();

	void PlayShake(const FChronosShakeSettings& Settings) const;
	void PlayImpactSound(USoundBase* Sound, const FVector& Location) const;
	void SpawnImpactEffect(UNiagaraSystem* Effect, const FVector& Location) const;
	/** Fator de tempo do mundo (Chronos). O hitstop do jogador nao entra: deixaria o som quase parado. */
	float GetWorldTimeScale() const;

	TMap<EChronosFeedbackCue, int32> CueCounts;
	TArray<TWeakObjectPtr<AChronosAfterimage>> Afterimages;
	/** Rastro na origem da janela de Esquiva Perfeita (o dash aereo nao tem janela). */
	TWeakObjectPtr<AChronosAfterimage> DodgeOriginAfterimage;
};
