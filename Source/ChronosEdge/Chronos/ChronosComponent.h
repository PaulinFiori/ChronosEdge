#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChronosComponent.generated.h"

/** Acoes do jogador que recarregam a barra de Chronos. */
UENUM(BlueprintType)
enum class EChronosGainSource : uint8
{
	ComboHit		UMETA(DisplayName = "Golpe leve na janela de combo"),
	Execution		UMETA(DisplayName = "Finalizacao de inimigo"),
	PerfectDodge	UMETA(DisplayName = "Esquiva perfeita"),
	PerfectParry	UMETA(DisplayName = "Parry perfeito")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChronosStateChanged, bool, bIsActive, float, TimeScale);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChronosValueChanged, float, Current, float, Max);

/**
 * Barra e modo Chronos do jogador (GDD v2.2, secao 4.2).
 * Todos os tempos sao em segundos (DeltaTime). Os valores de balanceamento sao editaveis por classe.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UChronosComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChronosComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos", meta = (ClampMin = "1.0"))
	float MaxChronos = 100.0f;

	/** Valor da barra no BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos", meta = (ClampMin = "0.0"))
	float InitialChronos = 0.0f;

	/** Minimo para ligar. Ligar nao tem custo instantaneo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos", meta = (ClampMin = "0.0"))
	float ActivationThreshold = 50.0f;

	/** Pontos por segundo (Chronos Assistido usa 12.0). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos", meta = (ClampMin = "0.0"))
	float DrainRatePerSecond = 20.0f;

	/** Multiplicador de recarga do arquetipo (Agil 1.25, Equilibrado 1.0, Pesado 0.85). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Gain", meta = (ClampMin = "0.0"))
	float GainMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Gain", meta = (ClampMin = "0.0"))
	float ComboHitGain = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Gain", meta = (ClampMin = "0.0"))
	float ExecutionGain = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Gain", meta = (ClampMin = "0.0"))
	float PerfectDodgeGain = 15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Gain", meta = (ClampMin = "0.0"))
	float PerfectParryGain = 25.0f;

	/** CustomTimeDilation de inimigos, projeteis e perigos com o Chronos ligado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Time", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float TimeDilationFactor = 0.3f;

	/** CustomTimeDilation do dono (jogador) com o Chronos ligado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chronos|Time", meta = (ClampMin = "0.01"))
	float PlayerTimeDilation = 1.0f;

	UPROPERTY(BlueprintAssignable, Category = "Chronos")
	FOnChronosStateChanged OnChronosStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Chronos")
	FOnChronosValueChanged OnChronosValueChanged;

	/** Liga o Chronos se a barra estiver no limiar. Retorna true apenas se ligou agora. */
	UFUNCTION(BlueprintCallable, Category = "Chronos")
	bool TryActivate();

	/** Desliga mantendo o que sobrou na barra. */
	UFUNCTION(BlueprintCallable, Category = "Chronos")
	void DeactivateChronos();

	/** Alterna o estado. Retorna true se o Chronos ficou ligado. */
	UFUNCTION(BlueprintCallable, Category = "Chronos")
	bool ToggleChronos();

	/** Soma Amount * GainMultiplier. Ignorado com o Chronos ligado (trava de equilibrio). */
	UFUNCTION(BlueprintCallable, Category = "Chronos")
	void AddChronos(float Amount);

	/** AddChronos com o valor do GDD para a acao. */
	UFUNCTION(BlueprintCallable, Category = "Chronos")
	void AddChronosFromSource(EChronosGainSource Source);

	/** Consome a barra. Chamado pelo Tick; publico para os testes. */
	void AdvanceChronos(float DeltaSeconds);

	UFUNCTION(BlueprintPure, Category = "Chronos")
	bool IsChronosActive() const { return bIsChronosActive; }

	UFUNCTION(BlueprintPure, Category = "Chronos")
	float GetChronos() const { return CurrentChronos; }

	/** Fator de tempo do mundo afetado: TimeDilationFactor se ligado, senao 1.0. */
	UFUNCTION(BlueprintPure, Category = "Chronos|Time")
	float GetChronosTimeScale() const { return bIsChronosActive ? TimeDilationFactor : 1.0f; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetChronosValue(float NewValue);
	void SetChronosActive(bool bNewActive);

	UPROPERTY(VisibleInstanceOnly, Category = "Chronos")
	float CurrentChronos = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Chronos")
	bool bIsChronosActive = false;
};
