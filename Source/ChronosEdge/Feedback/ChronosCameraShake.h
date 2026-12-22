#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraShakeBase.h"
#include "ChronosCameraShake.generated.h"

/** Oscilacao senoidal curta que decai ate zero. O Scale do StartCameraShake multiplica as amplitudes. */
UCLASS()
class CHRONOSEDGE_API UChronosCameraShakePattern : public UCameraShakePattern
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Shake", meta = (ClampMin = "0.01"))
	float Duration = 0.2f;

	/** Oscilacoes por segundo. */
	UPROPERTY(EditAnywhere, Category = "Shake", meta = (ClampMin = "0.0"))
	float Frequency = 18.0f;

	/** Graus. Pequeno de proposito: o lock-on e o gancho miram pela camera. */
	UPROPERTY(EditAnywhere, Category = "Shake")
	FRotator RotationAmplitude = FRotator(0.7f, 0.45f, 0.35f);

	/** Centimetros, no espaco da camera. */
	UPROPERTY(EditAnywhere, Category = "Shake")
	FVector LocationAmplitude = FVector(0.0f, 2.0f, 3.0f);

private:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual void ScrubShakePatternImpl(const FCameraShakePatternScrubParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual void StopShakePatternImpl(const FCameraShakePatternStopParams& Params) override;
	virtual bool IsFinishedImpl() const override { return Elapsed >= Duration; }

	void Evaluate(FCameraShakePatternUpdateResult& OutResult) const;

	float Elapsed = 0.0f;
};

/** Tremor padrao, usado enquanto nao houver um asset de CameraShake atribuido. */
UCLASS()
class CHRONOSEDGE_API UChronosCameraShake : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UChronosCameraShake(const FObjectInitializer& ObjectInitializer);
};
