#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ChronosEnemyOverheadWidget.generated.h"

class AChronosEnemyBase;
class UChronosLockOnComponent;
class UProgressBar;
class UTextBlock;

/**
 * Base do widget sobre o inimigo (WBP_EnemyOverhead): HP, postura, estado e marcador de lock-on.
 * O inimigo chama BindToEnemy e RefreshValues a cada Tick; os nomes dos BindWidget precisam ser exatos.
 */
UCLASS()
class CHRONOSEDGE_API UChronosEnemyOverheadWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Guarda o inimigo e passa a ouvir o lock-on (pode ser nulo). Repetir com os mesmos e barato. */
	UFUNCTION(BlueprintCallable, Category = "Chronos|Overhead")
	void BindToEnemy(AChronosEnemyBase* InEnemy, UChronosLockOnComponent* InLockOn);

	UFUNCTION(BlueprintCallable, Category = "Chronos|Overhead")
	void RefreshValues();

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|Overhead", meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(BlueprintReadOnly, Category = "Chronos|Overhead", meta = (BindWidget))
	TObjectPtr<UProgressBar> PostureBar;

	/** "STAGGER", o aviso de ataque ou o nome do inimigo. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|Overhead", meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;

	/** Visivel so quando este inimigo e o alvo do lock-on. */
	UPROPERTY(BlueprintReadOnly, Category = "Chronos|Overhead", meta = (BindWidget))
	TObjectPtr<UWidget> LockOnMarker;

private:
	UFUNCTION()
	void HandleTargetChanged(AActor* NewTarget);

	void SetMarkerVisible(bool bVisible);

	TWeakObjectPtr<AChronosEnemyBase> EnemySource;
	TWeakObjectPtr<UChronosLockOnComponent> LockOnSource;
};
