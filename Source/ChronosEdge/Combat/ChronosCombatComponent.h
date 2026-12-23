#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Feedback/ChronosFeedbackCue.h"
#include "ChronosCombatComponent.generated.h"

class AChronosEnemyBase;
class UChronosWeaponData;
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
	Stagger,
	HeavyHit,
	/** Golpe pesado num inimigo ja em Stagger. */
	Finisher,
	/** Golpe pesado que zerou a Postura. */
	PostureBreak
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChronosCombatEvent, EChronosCombatEvent, Event);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChronosAttackSwing, bool, bHeavy, int32, ComboIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnChronosCombatCue, EChronosFeedbackCue, Cue, FVector, Location);

/**
 * Combate do jogador: HP, stamina, janelas de timing e golpes leve e pesado (GDD v2.2, secoes 4.1 e 5).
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

	/**
	 * Comprimento do dash da esquiva (chao e ar), em cm. O GDD nao define: valor de game feel.
	 * A velocidade e DashDistance / DashDuration. 0 desliga o deslocamento.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash", meta = (ClampMin = "0.0"))
	float DashDistance = 400.0f;

	/** Duracao do dash, em segundos do jogador (o CustomTimeDilation dele estica o dash). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Dash", meta = (ClampMin = "0.01"))
	float DashDuration = 0.2f;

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

	/** Golpe carregado / quebra (GDD secao 5.2: 30 de Stamina, 35 a 45 de dano). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Heavy Attack", meta = (ClampMin = "0.0"))
	float HeavyAttackStaminaCost = 30.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Heavy Attack", meta = (ClampMin = "0.0"))
	float HeavyAttackDamage = 40.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Heavy Attack", meta = (ClampMin = "0.0"))
	float HeavyPostureDamage = 35.0f;

	/** Multiplicador do golpe pesado contra um inimigo em Stagger. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Heavy Attack", meta = (ClampMin = "1.0"))
	float FinisherDamageMultiplier = 2.0f;

	/** Duracao do swing pesado: bloqueia os dois ataques. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Heavy Attack", meta = (ClampMin = "0.0"))
	float HeavyAttackCooldown = 0.45f;

	/** Passiva do Equilibrado (GDD secao 5.1): dano a mais no primeiro golpe que acertar apos a troca. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Attack", meta = (ClampMin = "1.0"))
	float SwapDamageMultiplier = 1.2f;

	/** Golpes da cadeia leve; depois do ultimo, volta ao primeiro. */
	static constexpr int32 ComboStepCount = 3;

	/** Etapa do combo em andamento (1 a ComboStepCount), ou 0 se a janela ja fechou. */
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetComboStep() const;

	/** Passa a usar os numeros da arma. Nao mexe no combo nem no swing em andamento. */
	void ApplyWeapon(const UChronosWeaponData& Weapon);

	/** Arma o bonus de dano da troca. */
	void NotifyWeaponSwapped() { bSwapBonusPending = true; }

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

	/** Idem, no golpe pesado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Hitstop", meta = (ClampMin = "0.0"))
	float HeavyHitstopDuration = 0.08f;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChronosCombatEvent OnCombatEvent;

	/** Um swing comecou, acertando ou nao. ComboIndex (0 a ComboStepCount-1) e o golpe da cadeia leve; 0 no pesado. */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChronosAttackSwing OnAttackSwing;

	/** Momentos de impacto, com o ponto onde aconteceram (audio, VFX e tremor). */
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnChronosCombatCue OnFeedbackCue;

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

	/** Golpe pesado: mesmo alcance do leve, gasta Stamina. Retorna true se conectou. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool HeavyAttack();

	/** Aplica um golpe pesado ja conectado. Nao gasta Stamina e interrompe a cadeia de combo. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool ApplyHeavyHit(AChronosEnemyBase* Target);

	/** O swing anterior ja terminou? */
	bool IsSwingReady() const;

	/** Texto do aviso de cada evento, para as HUDs. Vazio se o evento nao tem aviso proprio. */
	static const TCHAR* GetEventMessage(EChronosCombatEvent Event);

	/** Abre a janela de parry. Retorna false em recuperacao de um parry errado. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartParry();

	/**
	 * No chao: esquiva com janela perfeita. No ar: dash aereo, 1 por salto.
	 * Os dois deslocam na direcao do input; sem input, para longe do alvo travado ou para a frente.
	 * Uma esquiva nova substitui o dash em andamento (os impulsos nao somam).
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool Dodge();

	/** Cancela o dash em andamento (morte, gancho). */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void StopDash();

	/**
	 * Enquanto a janela de Esquiva Perfeita esta aberta, devolve de onde a esquiva saiu:
	 * golpes que acertariam esse ponto ainda contam, mesmo que o dash ja tenha tirado o jogador dali.
	 */
	bool GetDodgeAfterimage(FVector& OutLocation) const;

	/** Resolve um golpe de inimigo contra o jogador. Projeteis passam bCanBeParried = false. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	EChronosHitResult ReceiveHit(float Damage, AChronosEnemyBase* Attacker, bool bCanBeParried = true);

	/** Chamado ao pousar e ao acertar o gancho. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ResetAirDash() { AirDashesUsed = 0; }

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
	float GetDodgeWindowSeconds() const { return bUseWindowAssist ? AssistDodgeWindow : DodgeWindow; }
	FVector GetDashDirection() const;
	void StartDash(bool bInAir);
	/** Gasta o custo e ocupa o swing. O golpe no ar tambem conta: o cooldown vale mesmo sem conectar. */
	bool TryStartSwing(float StaminaCost, float Cooldown);
	/** Inimigo vivo mais proximo na esfera a frente, ou nulo. */
	AChronosEnemyBase* FindMeleeTarget() const;
	/** Multiplicador do bonus de troca; o gasta. */
	float ConsumeSwapBonus();
	/** Retorna true se este dano iniciou o Stagger. */
	bool DamagePosture(AChronosEnemyBase& Enemy, float Amount);
	void GainChronos(EChronosGainSource Source) const;
	/** Cristais do dono, ou nulo. */
	const class UChronosCrystalComponent* FindCrystals() const;
	/** Dano de HP com os bonus que dependem do alvo. */
	float ScaleDamageFor(const AChronosEnemyBase& Target, float Damage) const;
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
	double AttackReadyTime = Never;
	/** Ate quando o proximo golpe leve encadeia; fixado no acerto, com a arma daquele golpe. */
	double ComboDeadline = Never;
	int32 ComboStep = 0;
	bool bSwapBonusPending = false;
	double LastStaminaSpendTime = Never;
	double LastEventTime = Never;
	double LastStaggerTime = Never;
	double HitstopEndTime = Never;
	FVector DodgeOrigin = FVector::ZeroVector;
	bool bInHitstop = false;
	EChronosCombatEvent LastEvent = EChronosCombatEvent::None;
	/** Dashes aereos gastos neste salto: 1 disponivel, mais os do cristal Cinetico. */
	int32 AirDashesUsed = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Combat")
	bool bIsDead = false;
};
