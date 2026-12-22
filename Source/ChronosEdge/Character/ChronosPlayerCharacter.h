#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "ChronosPlayerCharacter.generated.h"

class UChronosCombatComponent;
class UChronosComponent;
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

	UChronosLockOnComponent* GetLockOnComponent() const { return LockOnComponent; }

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

	virtual void Landed(const FHitResult& Hit) override;
	virtual void PostInitializeComponents() override;

protected:
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

private:
	void CreateTestInput();
	void ToggleChronosInput();
	void RestartInput();

	/** Solta o lock-on, desliga o Chronos e tira o controle de movimento. */
	UFUNCTION()
	void HandlePlayerDied();
	void DebugFillChronosInput();
	void LightAttackInput();
	void ParryInput();
	void DodgeInput();
	void LockOnInput();
	void NextTargetInput();
	void PreviousTargetInput();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chronos", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosComponent> ChronosComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosCombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LockOn", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosLockOnComponent> LockOnComponent;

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
