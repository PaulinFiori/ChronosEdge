#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "ChronosPlayerCharacter.generated.h"

class UChronosCombatComponent;
class UChronosComponent;
class UChronosCrystalComponent;
class UChronosDeathScreenWidget;
class UChronosFeedbackComponent;
class UChronosHUDWidget;
class UChronosPauseMenuWidget;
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

	UChronosLockOnComponent* GetLockOnComponent() const { return LockOnComponent; }

	UChronosFeedbackComponent* GetFeedbackComponent() const { return FeedbackComponent; }

	/** Teclas do golpe pesado. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<FKey> HeavyAttackKeys = { EKeys::E };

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

	virtual void Landed(const FHitResult& Hit) override;
	virtual void PostInitializeComponents() override;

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

	/** Solta o lock-on, desliga o Chronos e tira o controle de movimento e de camera. */
	UFUNCTION()
	void HandlePlayerDied();
	void DebugFillChronosInput();
	void LightAttackInput();
	void HeavyAttackInput();
	void ParryInput();
	void DodgeInput();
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

	UPROPERTY(Transient)
	TObjectPtr<UChronosHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UChronosPauseMenuWidget> PauseMenuWidget;

	UPROPERTY(Transient)
	TObjectPtr<UChronosDeathScreenWidget> DeathScreenWidget;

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
	TObjectPtr<UInputAction> LockOnAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> NextTargetAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PreviousTargetAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RestartAction;
};
