#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ChronosPlayerCharacter.generated.h"

class UChronosComponent;
class UInputAction;
class UInputMappingContext;

/**
 * Classe base do personagem do jogador. Dona da barra de Chronos.
 * O jogador nao se registra no UChronosTimeSubsystem: ele continua em 1.0x.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AChronosPlayerCharacter();

	UChronosComponent* GetChronosComponent() const { return ChronosComponent; }

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

private:
	void CreateTestInput();
	void ToggleChronosInput();
	void DebugFillChronosInput();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chronos", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UChronosComponent> ChronosComponent;

	// Input de teste montado em C++, ate existirem os assets IA_* / IMC_* de combate.
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> TestMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleChronosAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DebugFillChronosAction;
};
