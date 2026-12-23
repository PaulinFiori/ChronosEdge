#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "Feedback/ChronosFeedbackCue.h"
#include "TimerManager.h"
#include "ChronosPlayerCharacter.generated.h"

class UAnimMontage;
class UChronosCombatComponent;
class UChronosComponent;
class UChronosCrystalComponent;
class UChronosDeathScreenWidget;
class UChronosFeedbackComponent;
class UChronosHUDWidget;
class UChronosPauseMenuWidget;
class UChronosWeaponComponent;
class UChronosLockOnComponent;
class UInputAction;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPauseToggled, bool, bPaused);

/**
 * Classe base do personagem do jogador. Dona da barra de Chronos e do combate.
 * O jogador nao se registra no UChronosTimeSubsystem: ele continua em 1.0x.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AChronosPlayerCharacter();

	UChronosComponent* GetChronosComponent() const { return ChronosComponent; }
	UChronosCombatComponent* GetCombatComponent() const { return CombatComponent; }

	UChronosCrystalComponent* GetCrystalComponent() const { return CrystalComponent; }

	UChronosWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

	UChronosLockOnComponent* GetLockOnComponent() const { return LockOnComponent; }

	UChronosFeedbackComponent* GetFeedbackComponent() const { return FeedbackComponent; }

	/**
	 * Segurar o botao de ataque por este tempo solta o golpe pesado (carregado) sozinho; soltar antes da o leve.
	 * O GDD nao define o numero.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input", meta = (ClampMin = "0.05"))
	float HeavyHoldTime = 0.3f;

	/** Aperto do botao de ataque: comeca a carregar. */
	void PressAttack();

	/** Soltura: se o pesado ainda nao saiu, da o golpe leve. */
	void ReleaseAttack();

	/** Desiste da carga sem atacar. */
	void CancelAttackCharge();

	/** Teclas extras do golpe pesado, sem segurar. Nenhuma por padrao. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> HeavyAttackKeys;

	/** Teclas da troca de arma. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> SwapWeaponKeys = { EKeys::Q, EKeys::ThumbMouseButton };

	/** Teclas de agachar (segurar). O GDD nao preve agachar: os numeros sao de game feel. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> CrouchKeys = { EKeys::C };

	/** Velocidade agachado, como fracao da velocidade andando. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrouchSpeedScale = 0.5f;

	/** Agacha, se estiver vivo. */
	void StartCrouch();
	void StopCrouch();

	/** Agachado, pular levanta primeiro. */
	virtual void Jump() override;

	/** Teclas de lock-on do input de teste (editaveis no Blueprint filho). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> LockOnKeys = { EKeys::Tab, EKeys::MiddleMouseButton };

	/** Com lock-on ativo: passa ao alvo mais distante. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> NextTargetKeys = { EKeys::MouseScrollUp };

	/** Com lock-on ativo: volta ao alvo mais proximo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> PreviousTargetKeys = { EKeys::MouseScrollDown };

	/** Teclas de pausa. No editor (PIE) o Esc encerra o jogo antes de chegar aqui: use P. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> PauseKeys = { EKeys::Escape, EKeys::P };

	/** Disparado quando TogglePause muda o estado da pausa. */
	UPROPERTY(BlueprintAssignable, Category = "Pause")
	FOnPauseToggled OnPauseToggled;

	/** Pausa ou retoma o jogo e mostra ou esconde o cursor. */
	UFUNCTION(BlueprintCallable, Category = "Pause")
	void TogglePause();

	/** Teclas que reiniciam a arena depois da morte. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> RestartKeys = { EKeys::R };

	/** Com o jogador morto, recarrega o nivel atual. Vivo, nao faz nada e retorna false. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool RestartArena();

	/** Recarrega o nivel atual, vivo ou morto, devolvendo o input ao jogo. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ReloadArena();

	/** Widgets criados no BeginPlay. Sem classe definida, o AChronosDebugHUD continua desenhando a parte. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UChronosHUDWidget> HUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UChronosPauseMenuWidget> PauseMenuWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UChronosDeathScreenWidget> DeathScreenWidgetClass;

	UChronosHUDWidget* GetHUDWidget() const { return HUDWidget; }
	UChronosPauseMenuWidget* GetPauseMenuWidget() const { return PauseMenuWidget; }
	UChronosDeathScreenWidget* GetDeathScreenWidget() const { return DeathScreenWidget; }

	/** Tocada em toda esquiva ou dash aereo que sai. Opcional. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DodgeMontage;

	/** Tocada na morte; a montagem nao deve sair sozinha (Enable Auto Blend Out desligado). Opcional. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	virtual void Landed(const FHitResult& Hit) override;
	virtual void PostInitializeComponents() override;

	/** Deslocamento da camera sobre o ombro (cm, no espaco do SpringArm): deixa o centro da tela livre para a mira. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	FVector CameraShoulderOffset = FVector(0.0f, 60.0f, 60.0f);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

private:
	void CreateTestInput();
	/** Cria os widgets configurados; so para o jogador local, e uma vez. */
	void CreateWidgets();
	/** Mostra o cursor e libera os cliques nos menus, ou devolve o input ao jogo. */
	void SetMenuInput(bool bMenu);
	void ToggleChronosInput();
	void RestartInput();

	/** O gancho levanta o personagem. */
	UFUNCTION()
	void HandleGrappleUsed(float Cooldown);

	/** Solta o lock-on, desliga o Chronos e tira o controle de movimento e de camera. */
	UFUNCTION()
	void HandlePlayerDied();
	void DebugFillChronosInput();
	/** Toca a montagem da esquiva. */
	UFUNCTION()
	void HandleCombatCue(EChronosFeedbackCue Cue, FVector Location);
	/** A carga completou: solta o pesado assim que o swing anterior permitir. */
	void ReleaseChargedAttack();
	void HeavyAttackInput();
	void ParryInput();
	void DodgeInput();
	void SwapWeaponInput();
	void LockOnInput();
	void NextTargetInput();
	void PreviousTargetInput();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chronos", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosComponent> ChronosComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosCombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosCrystalComponent> CrystalComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LockOn", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosLockOnComponent> LockOnComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Feedback", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosFeedbackComponent> FeedbackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosWeaponComponent> WeaponComponent;

	UPROPERTY(Transient)
	TObjectPtr<UChronosHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UChronosPauseMenuWidget> PauseMenuWidget;

	UPROPERTY(Transient)
	TObjectPtr<UChronosDeathScreenWidget> DeathScreenWidget;

	FTimerHandle AttackChargeTimer;

	// Input de teste montado em C++, ate existirem os assets IA_* / IMC_* de combate.
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> TestMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleChronosAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DebugFillChronosAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LightAttackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ParryAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HeavyAttackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SwapWeaponAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LockOnAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> NextTargetAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PreviousTargetAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RestartAction;
};
