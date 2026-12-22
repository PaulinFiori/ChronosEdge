#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ChronosTestListener.generated.h"

/** Recebe os delegates dinamicos nos testes (o UHT nao aceita UCLASS dentro de WITH_DEV_AUTOMATION_TESTS). */
UCLASS(Transient)
class UChronosTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleTargetChanged(AActor* NewTarget) { ++TargetChanges; LastTarget = NewTarget; }

	UFUNCTION()
	void HandlePauseToggled(bool bPaused) { ++PauseChanges; bLastPaused = bPaused; }

	UFUNCTION()
	void HandlePlayerDied() { ++Deaths; }

	int32 Deaths = 0;
	int32 TargetChanges = 0;
	int32 PauseChanges = 0;
	bool bLastPaused = false;

	UPROPERTY()
	TObjectPtr<AActor> LastTarget;
};
