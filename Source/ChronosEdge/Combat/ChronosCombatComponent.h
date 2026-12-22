#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChronosCombatComponent.generated.h"

class AChronosEnemyBase;
enum class EChronosGainSource : uint8;

/** Resultado de um golpe recebido pelo jogador. */
UENUM(BlueprintType)
enum class EChronosHitResult : uint8
{
	Damaged,
	Parried,
	PerfectDodged,
	/** O jogador ja estava morto: o golpe nao faz nada. */
	Ignored
};

/** Ultimo evento de combate do jogador, para HUD, VFX e audio. */
UENUM(BlueprintType)
enum class EChronosCombatEvent : uint8
{
	None,
	ComboHit,
	PerfectParry,
	PerfectDodge,
	Damaged,
	Execution,
	Stagger
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChronosCombatEvent, EChronosCombatEvent, Event);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);

/**
 * Combate do jogador: HP, stamina, janelas de timing e golpe leve (GDD v2.2, secoes 4.1 e 5).
 * Tempos em segundos do mundo: o CustomTimeDilation do Chronos nao altera as janelas.
 * Os padroes sao os do arquetipo Equilibrado.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UChronosCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChronosCombatComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Stamina", meta = (ClampMin = "1.0"))
	float MaxStamina = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Stamina", meta = (ClampMin = "0.0"))
	float StaminaRegenPerSecond = 28.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Stamina", meta = (ClampMin = "0.0"))
	float StaminaRegenDelay = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Stamina", meta = (ClampMin = "0.0"))
	float LightAttackStaminaCost = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Stamina", meta = (ClampMin = "0.0"))
	float GroundDodgeStaminaCost = 20.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Stamina", meta = (ClampMin = "0.0"))
	float AirDashStaminaCost = 25.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Windows", meta = (ClampMin = "0.0"))
	float ParryWindow = 0.133f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Windows", meta = (ClampMin = "0.0"))
	float DodgeWindow = 0.166f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Windows", meta = (ClampMin = "0.0"))
	float ComboWindow = 0.300f;

	/** Recuperacao de um parry errado, contada do aperto. O parry perfeito a zera. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Windows", meta = (ClampMin = "0.0"))
	float ParryCooldown = 0.45f;

	/** Assistencia de Janela (GDD secao 9). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Assist")
	bool bUseWindowAssist = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Assist", meta = (ClampMin = "0.0"))
	float AssistParryWindow = 0.200f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Assist", meta = (ClampMin = "0.0"))
	float AssistDodgeWindow = 0.250f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "0.0"))
	float LightAttackDamage = 15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "0.0"))
	float LightPostureDamage = 15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "1.0"))
	float ComboDamageMultiplier = 1.15f;

	/** Tempo minimo entre golpes leves (duracao do swing). A ComboWindow so comeca a contar depois dele. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "0.0"))
	float LightAttackCooldown = 0.22f;

	/** Alcance do golpe a partir do centro do jogador, em cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "0.0"))
	float AttackRange = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "1.0"))
	float AttackRadius = 60.0f;

	/** Dano de Postura do parry no atacante. 100 forca o Stagger imediato. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "0.0"))
	float ParryPostureDamage = 100.0f;

	/** Micro-congelamento do jogador e do inimigo no golpe leve. 0 desliga. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Hitstop", meta = (ClampMin = "0.0"))
	float HitstopDuration = 0.04f;

	/** Idem, no parry perfeito. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Hitstop", meta = (ClampMin = "0.0"))
	float ParryHitstopDuration = 0.08f;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChronosCombatEvent OnCombatEvent;

	/** Disparado uma vez, quando o HP chega a 0. */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnPlayerDied OnPlayerDied;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const { return bIsDead; }

	/** Golpe leve: esfera curta a frente, atinge o inimigo mais proximo. Retorna true se conectou; ignorado durante o LightAttackCooldown. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool LightAttack();

	/** Aplica um golpe leve ja conectado (chamado pelo LightAttack e futuros notifies). */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool ApplyLightHit(AChronosEnemyBase* Target);

	/** Abre a janela de parry. Retorna false em recuperacao de um parry errado. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartParry();

	/** No chao: esquiva com janela perfeita. No ar: dash aereo, 1 por salto. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Dodge();

	/** Resolve um golpe de inimigo contra o jogador. Projeteis passam bCanBeParried = false. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	EChronosHitResult ReceiveHit(float Damage, AChronosEnemyBase* Attacker, bool bCanBeParried = true);

	/** Chamado ao pousar e ao acertar o gancho. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ResetAirDash() { bAirDashAvailable = true; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetStamina() const { return CurrentStamina; }

	/** Gasta Cost e reinicia a pausa da regeneracao. Sem stamina suficiente, nao gasta nada e retorna false. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TrySpendStamina(float Cost);

	UFUNCTION(BlueprintPure, Category = "Combat")
	EChronosCombatEvent GetLastEvent() const { return LastEvent; }

	/** Segundos desde o ultimo evento; valor alto se nao houve nenhum. */
	float GetTimeSinceLastEvent() const { return TimeSince(LastEventTime); }

	/** Segundos desde o ultimo Stagger causado pelo jogador. */
	float GetTimeSinceStagger() const { return TimeSince(LastStaggerTime); }

	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	double Now() const;
	float TimeSince(double Time) const;
	bool IsWindowOpen(double StartTime, float Window) const;
	void DamagePosture(AChronosEnemyBase& Enemy, float Amount);
	void GainChronos(EChronosGainSource Source) const;
	void Report(EChronosCombatEvent Event);
	void ApplyHitstop(float Duration, AChronosEnemyBase* Enemy);
	void EndHitstop();

	static constexpr double Never = -1.e9;

	UPROPERTY(VisibleInstanceOnly, Category = "Combat")
	float CurrentHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Combat")
	float CurrentStamina = 100.0f;

	double ParryStartTime = Never;
	double DodgeStartTime = Never;
	double ParryReadyTime = Never;
	double LightAttackReadyTime = Never;
	double LastComboHitTime = Never;
	double LastStaminaSpendTime = Never;
	double LastEventTime = Never;
	double LastStaggerTime = Never;
	double HitstopEndTime = Never;
	bool bInHitstop = false;
	EChronosCombatEvent LastEvent = EChronosCombatEvent::None;
	bool bAirDashAvailable = true;

	UPROPERTY(VisibleInstanceOnly, Category = "Combat")
	bool bIsDead = false;
};
