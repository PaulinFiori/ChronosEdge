#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChronosLockOnComponent.generated.h"

class AChronosEnemyBase;
class APlayerController;
class USpringArmComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLockOnTargetChanged, AActor*, NewTarget);

/**
 * Trava a mira num AChronosEnemyBase vivo: gira camera e personagem para o alvo enquanto durar.
 * Usa o delta do proprio dono, entao o Chronos (que so desacelera o resto) nao atrasa a camera.
 * Em alvo aereo (bIsAerialTarget) tambem afasta o SpringArm do dono, se houver um.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UChronosLockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UChronosLockOnComponent();

	/** Distancia maxima (cm) para travar ou pular para um alvo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn", meta = (ClampMin = "0.0"))
	float LockOnRange = 1500.0f;

	/** Alem desta distancia o alvo atual e solto. Maior que LockOnRange para nao ficar ligando e desligando. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn", meta = (ClampMin = "0.0"))
	float LockOnBreakRange = 1800.0f;

	/** Meio-angulo do cone da camera para considerar um alvo, em graus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxAimAngleDegrees = 45.0f;

	/** Parede entre a camera e o inimigo impede travar nele (nao solta um alvo ja travado). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn")
	bool bRequireLineOfSight = true;

	/** Ao perder o alvo (morte ou distancia), tenta o proximo dentro do cone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn")
	bool bAutoRetarget = true;

	/** Velocidade da interpolacao de camera e corpo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn|Camera", meta = (ClampMin = "0.0"))
	float RotationInterpSpeed = 10.0f;

	/** Somado ao pitch ate o alvo: olha um pouco de cima, para o jogador nao tapar o inimigo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn|Camera")
	float CameraPitchOffset = -15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn|Camera")
	float MinCameraPitch = -60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn|Camera")
	float MaxCameraPitch = 30.0f;

	/** Somado ao TargetArmLength do SpringArm enquanto o alvo travado for aereo, em cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn|Camera", meta = (ClampMin = "0.0"))
	float AerialArmExtraLength = 250.0f;

	/** Velocidade com que o SpringArm afasta e volta (0 = na hora). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn|Camera", meta = (ClampMin = "0.0"))
	float ArmInterpSpeed = 4.0f;

	/** Disparado ao travar, trocar ou soltar (NewTarget nulo). */
	UPROPERTY(BlueprintAssignable, Category = "LockOn")
	FOnLockOnTargetChanged OnLockOnTargetChanged;

	/** Botao de lock-on: sem alvo, trava no mais proximo do cone; travado, solta. */
	UFUNCTION(BlueprintCallable, Category = "LockOn")
	void ToggleLockOn();

	/**
	 * Com lock-on ativo, passa para o proximo alvo mais distante (bFarther) ou mais proximo, dando a volta
	 * no fim da fila. Sem outro candidato no cone, mantem o atual. Sem lock-on, nao faz nada.
	 */
	UFUNCTION(BlueprintCallable, Category = "LockOn")
	void SwitchTarget(bool bFarther);

	UFUNCTION(BlueprintCallable, Category = "LockOn")
	void Unlock();

	UFUNCTION(BlueprintPure, Category = "LockOn")
	bool IsLockedOn() const { return Target.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "LockOn")
	AChronosEnemyBase* GetTarget() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Inimigos vivos no alcance, no cone e visiveis, do mais proximo ao mais distante, fora Excluded. */
	TArray<AChronosEnemyBase*> FindCandidates(const AChronosEnemyBase* Excluded) const;
	void SetTarget(AChronosEnemyBase* NewTarget);
	void StartControlOverride();
	void StopControlOverride();
	void RotateTowards(const AActor& Enemy, float DeltaTime);
	void UpdateCameraArm(float DeltaTime);

	TWeakObjectPtr<AChronosEnemyBase> Target;

	/** Controller com o olhar bloqueado por este componente. */
	TWeakObjectPtr<APlayerController> OverriddenController;

	/** SpringArm afastado por este componente, e o comprimento que tinha antes. */
	TWeakObjectPtr<USpringArmComponent> AdjustedArm;
	float BaseArmLength = 0.0f;

	bool bLocked = false;
	bool bSavedOrientToMovement = false;
};
