#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChronosHUDWidget.generated.h"

class UChronosCombatComponent;
class UChronosComponent;
class UChronosWeaponComponent;
class UGrappleComponent;
class UProgressBar;
class UTextBlock;

/**
 * Base da HUD de combate (WBP_HUD_Combat): HP, stamina, Chronos e recarga do gancho.
 * O Widget Blueprint so monta o visual; os nomes dos BindWidget precisam ser exatos.
 */
UCLASS()
class CHRONOSEDGE_API UChronosHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Segundos do mundo que cada aviso de combate fica na tela, e o trecho final em que some. */
	static constexpr float FeedbackDuration = 1.0f;
	static constexpr float FeedbackFadeTime = 0.4f;

	/** Guarda os componentes (qualquer um pode ser nulo), ouve a recarga do gancho e atualiza. */
	UFUNCTION(BlueprintCallable, Category = "Chronos|HUD")
	void BindToPlayer(UChronosCombatComponent* InCombat, UChronosComponent* InChronos, UGrappleComponent* InGrapple);

	/** De onde sai o nome da arma; pode ser nulo. */
	void SetWeaponSource(UChronosWeaponComponent* InWeapons);

	/** Le os componentes e atualiza os valores e os widgets. Chamado a cada Tick. */
	UFUNCTION(BlueprintCallable, Category = "Chronos|HUD")
	void RefreshValues();

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float Health = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float MaxHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float HealthPercent = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float Stamina = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float MaxStamina = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float StaminaPercent = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float Chronos = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float MaxChronos = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float ChronosPercent = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	bool bChronosActive = false;

	/** A barra chegou ao limiar de ativacao. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	bool bChronosReady = false;

	/** Segundos para o gancho recarregar; 0 = pronto. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD")
	float GrappleCooldownRemaining = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> StaminaText;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> ChronosBar;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> ChronosText;

	/** "ATIVO", "PRONTO" ou "CARREGANDO". */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> ChronosStateText;

	/** "GANCHO: PRONTO" ou "GANCHO: 1.2s" na recarga. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> GrappleText;

	/** "ARMA: <nome>" da arma na mao e, em recarga, o tempo para trocar de novo. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WeaponText;

	/** "COMBO!", "PARRY PERFEITO!", "STAGGER" etc. Opcional: sem ele o AChronosDebugHUD escreve os avisos. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CombatFeedbackText;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION()
	void HandleCooldownStarted(float Duration);

	UFUNCTION()
	void HandleCooldownEnded();

	void SetGrappleRemaining(float Remaining);
	void RefreshCombatFeedback(const UChronosCombatComponent& Combat);

	TWeakObjectPtr<UChronosCombatComponent> CombatSource;
	TWeakObjectPtr<UChronosComponent> ChronosSource;
	TWeakObjectPtr<UGrappleComponent> GrappleSource;
	TWeakObjectPtr<UChronosWeaponComponent> WeaponSource;
};
