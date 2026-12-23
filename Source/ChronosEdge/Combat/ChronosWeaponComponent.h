#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChronosWeaponComponent.generated.h"

class UAnimMontage;
class UChronosWeaponData;
class UStaticMeshComponent;

/**
 * Os 2 slots de arma do jogador (GDD secao 4.4): troca com cooldown de 1,5 s, sem mexer no combo.
 * Prende a malha da arma ativa na mao e passa os numeros dela ao UChronosCombatComponent.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UChronosWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 2;

	/** Arma de cada slot; o primeiro comeca na mao. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TArray<TObjectPtr<UChronosWeaponData>> Loadout;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.0"))
	float SwapCooldown = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FName HandSocket = TEXT("HandGrip_R");

	/** Poe a arma no slot (0 ou 1). No slot ativo, ja vale. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetWeapon(int32 Slot, UChronosWeaponData* Weapon);

	/** Passa para o outro slot. Recusa morto, pausado, em recarga ou com o outro slot vazio. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool SwapWeapon();

	UFUNCTION(BlueprintPure, Category = "Weapon")
	UChronosWeaponData* GetActiveWeapon() const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetActiveSlot() const { return ActiveSlot; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetSwapCooldownRemaining() const;

	/** Montagem escolhida no ultimo swing, ou nulo. */
	UAnimMontage* GetLastSwingMontage() const { return LastSwingMontage; }

	UStaticMeshComponent* GetWeaponMeshComponent() const { return WeaponMesh; }

	virtual void BeginPlay() override;

private:
	/** Atualiza a malha na mao e os numeros do combate com a arma ativa. */
	void ApplyActiveWeapon();

	UFUNCTION()
	void PlaySwing(bool bHeavy, int32 ComboIndex);

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> LastSwingMontage;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	int32 ActiveSlot = 0;
	double SwapReadyTime = 0.0;
};
