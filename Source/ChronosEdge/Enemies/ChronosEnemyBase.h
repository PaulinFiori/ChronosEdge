#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ChronosEnemyBase.generated.h"

class UAnimMontage;
class UChronosEnemyOverheadWidget;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
class UStaticMeshComponent;
class UWidgetComponent;

/**
 * Classe base dos inimigos comuns (Drone, Atirador, Espadachim).
 * Recebe a tag "Enemy" e e possuida automaticamente por um AChronosEnemyAIController.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	AChronosEnemyBase();

	/** CustomTimeDilation durante o hitstop. */
	static constexpr float HitstopTimeDilation = 0.01f;

	/** Nome mostrado sobre a cabeca quando nao ha estado a avisar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FText DisplayName;

	/** Alem desta distancia do jogador (cm) o widget sobre a cabeca some. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0"))
	float OverheadMaxDistance = 2000.0f;

	/** Alvo aereo: o lock-on afasta a camera enquanto estiver travado nele. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bIsAerialTarget = false;

	/** Tem Escudo: leva o bonus do cristal de Ruptura. Nenhum inimigo atual tem. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bHasShield = false;

	/** Falso: o AIController nao move este inimigo pela NavMesh na patrulha. */
	virtual bool UsesNavPatrol() const { return true; }

	/** Vale a pena puxar: longe o bastante de Puller para o gancho fazer diferenca. */
	virtual bool CanBePulledFrom(const AActor& Puller, float StopDistance, float MinTravel) const;

	UWidgetComponent* GetOverheadComponent() const { return OverheadComponent; }

	/** Arma na mao (socket HandGrip_R da malha). Sem StaticMesh, nao mostra nada. */
	UStaticMeshComponent* GetWeaponComponent() const { return WeaponComponent; }

	/** Golpe: acelerado para AttackImpactTime cair no fim da telegrafia. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> AttackMontage;

	/** Segundos do AttackMontage em que o golpe conecta. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation", meta = (ClampMin = "0.0"))
	float AttackImpactTime = 1.1f;

	/** Reacao aditiva ao dano; nao interrompe a telegrafia. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> HitReactMontage;

	/** Tocado esticado pela duracao do stagger. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> StaggerMontage;

	/** Sem montage de morte o inimigo e destruido na hora. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	/** Quanto o corpo fica no chao (s, na escala do inimigo) quando ha DeathMontage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation", meta = (ClampMin = "0.0"))
	float CorpseDuration = 3.5f;

	/** Widget sobre a cabeca, ou nulo sem classe definida (o AChronosDebugHUD desenha as barras). */
	UChronosEnemyOverheadWidget* GetOverheadWidget() const;

	/** Vivo, perto do jogador, a frente da camera e sem parede nem o jogador na frente. Player pode ser nulo. */
	bool ShouldShowOverhead(const FVector& ViewLocation, const FRotator& ViewRotation, const ACharacter* Player) const;

	/** Trecho final da telegrafia. */
	bool IsAttackImminent() const;

	/** Cor do corpo no pico do flash. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback")
	FLinearColor HitFlashColor = FLinearColor::White;

	/** Intensidade do flash, de 1 (golpe recem-levado) a 0 (apagado). */
	UFUNCTION(BlueprintPure, Category = "Combat|Feedback")
	float GetHitFlashAmount() const { return HitFlashAmount; }

	/** Duracao do flash ao tomar dano de HP ou de Postura. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback", meta = (ClampMin = "0.0"))
	float HitFlashDuration = 0.12f;

	/** Congela o inimigo (animacao, movimento, telegrafia e stagger) por Duration segundos. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Feedback")
	void ApplyHitstop(float Duration);

	/** Referencia: Espadachim (GDD secao 5.3). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1.0"))
	float MaxHealth = 120.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "1.0"))
	float MaxPosture = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float StaggerDuration = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Test Attack", meta = (ClampMin = "0.0"))
	float AttackDamage = 20.0f;

	/** Distancia entre centros para iniciar e acertar o ataque, em cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Test Attack", meta = (ClampMin = "0.0"))
	float AttackRange = 200.0f;

	/** Aviso antes do golpe, em segundos na escala do inimigo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Test Attack", meta = (ClampMin = "0.0"))
	float TelegraphDuration = 0.6f;

	/** Pausa entre ataques automaticos, em segundos na escala do inimigo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Test Attack", meta = (ClampMin = "0.0"))
	float AttackInterval = 2.0f;

	/** Ataca sozinho quando o jogador esta no alcance (teste na arena). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Test Attack")
	bool bAutoAttack = true;

	/** O jogador a esta distancia (cm, entre centros) tira o inimigo da patrulha. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Aggro", meta = (ClampMin = "0.0"))
	float AggroRadius = 900.0f;

	/** Alem desta distancia o inimigo desiste e volta a patrulhar. Deve ser maior que AggroRadius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Aggro", meta = (ClampMin = "0.0"))
	float LeashRadius = 1400.0f;

	/** Exige linha de visao para iniciar a perseguicao (o leash continua so por distancia). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Aggro")
	bool bDetectionLineOfSight = false;

	/**
	 * Puxa o inimigo ate StopDistance de Puller: cancela o ataque, anda ate um ponto no NavMesh parando
	 * em paredes, e fica StunDuration parado ao chegar. Tempos na escala do inimigo (Chronos).
	 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartPull(const AActor* Puller, float StopDistance, float Speed, float StunDuration);

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsBeingPulled() const { return bPulled; }

	/** True durante o puxao e a pausa depois dele: nao ataca nem anda. */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsInterrupted() const { return bPulled || PullStunRemaining > 0.0f; }

	/**
	 * Para onde o inimigo quer andar ao enfrentar Target. Retorna false para ficar parado.
	 * O corpo a corpo avanca ate o alcance do ataque.
	 */
	virtual bool GetEngagementDestination(const AActor& Target, FVector& OutDestination);

	/** Vira o corpo (so yaw) para Target. */
	void FaceTarget(const AActor& Target);

	/** Retorna true se este dano matou o inimigo. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool ApplyDamage(float Damage);

	/** Retorna true se este dano iniciou o Stagger. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool ApplyPostureDamage(float Damage);

	/** Comeca a telegrafia de um golpe contra Target. Falha se ocupado, atordoado ou morto. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartTestAttack(AActor* Target);

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetPosture() const { return CurrentPosture; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const { return CurrentHealth <= 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsStaggered() const { return StaggerRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsAttacking() const { return TelegraphRemaining > 0.0f; }

	/** True enquanto o corpo esta piscando. */
	bool IsHitFlashing() const;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Reaplica o fator de tempo ao controller que assumir o inimigo depois do BeginPlay. */
	virtual void PossessedBy(AController* NewController) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Fim da telegrafia: o golpe em si. O cooldown ja foi armado. */
	virtual void ResolveAttack(AActor* Target);

	/** Chamado a cada Tick em que o inimigo esta livre (sem stagger, puxao ou telegrafia). */
	virtual void UpdateLocomotion(float ScaledDelta) {}

	/** Onde o puxao termina; Desired fica a StopDistance de Puller. Retorna false se nao ha onde parar. */
	virtual bool FindPullDestination(const AActor& Puller, const FVector& Desired, FVector& OutDestination) const;

	/** Modo de movimento ao fim do puxao. Falling: a gravidade assenta no chao e volta a andar. */
	virtual EMovementMode GetPullExitMovementMode() const { return MOVE_Falling; }

	/** Chegada (ou bloqueio) do puxao. */
	virtual void OnPullFinished() {}

	/** HP zerado: toca o DeathMontage e deixa o corpo por CorpseDuration; sem ele, destroi na hora. */
	virtual void HandleDeath();

	/** Cancela o ataque e atordoa por Duration segundos (escala do inimigo), sem encurtar um stagger maior. */
	void ApplyStagger(float Duration);

	float GetChronosScale() const;

private:
	void StopMoving();
	bool PlayMontage(UAnimMontage* Montage, float PlayRate = 1.0f);
	void PlayHitReact();
	void UpdatePull(float ScaledDelta);
	void EndPull();
	void StartHitFlash();
	void StopHitFlash();
	void SetHitFlashAmount(float Amount);
	void UpdateFeedback();
	void UpdateOverhead();

	UPROPERTY(VisibleAnywhere, Category = "Combat")
	TObjectPtr<UStaticMeshComponent> WeaponComponent;

	float CorpseRemaining = 0.0f;

	// Em Screen space; a classe (WBP_EnemyOverhead) pode ser trocada no Blueprint filho.
	UPROPERTY(VisibleAnywhere, Category = "UI")
	TObjectPtr<UWidgetComponent> OverheadComponent;

	// M_ChronosHitFlash, aplicado como overlay: nao mexe nos materiais do corpo.
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Feedback")
	TObjectPtr<UMaterialInterface> HitFlashMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HitFlashInstance;

	double HitFlashEndTime = 0.0;
	float HitFlashAmount = 0.0f;
	double HitstopEndTime = 0.0;

	UPROPERTY(VisibleInstanceOnly, Category = "Combat")
	float CurrentHealth = 120.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Combat")
	float CurrentPosture = 100.0f;

	float StaggerRemaining = 0.0f;
	float TelegraphRemaining = 0.0f;
	float AttackCooldownRemaining = 0.0f;
	TWeakObjectPtr<AActor> AttackTarget;

	FVector PullDestination = FVector::ZeroVector;
	float PullSpeed = 0.0f;
	float PullStunRemaining = 0.0f;
	bool bPulled = false;
	bool bRestoreNoMovement = false;
};
