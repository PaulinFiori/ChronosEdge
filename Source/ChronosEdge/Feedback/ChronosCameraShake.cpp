#include "Feedback/ChronosCameraShake.h"

void UChronosCameraShakePattern::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(Duration);
}

void UChronosCameraShakePattern::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	Elapsed = 0.0f;
}

void UChronosCameraShakePattern::UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params,
	FCameraShakePatternUpdateResult& OutResult)
{
	Elapsed += Params.DeltaTime;
	Evaluate(OutResult);
}

void UChronosCameraShakePattern::ScrubShakePatternImpl(const FCameraShakePatternScrubParams& Params,
	FCameraShakePatternUpdateResult& OutResult)
{
	Elapsed = Params.AbsoluteTime;
	Evaluate(OutResult);
}

void UChronosCameraShakePattern::StopShakePatternImpl(const FCameraShakePatternStopParams& Params)
{
	if (Params.bImmediately)
	{
		Elapsed = Duration;
	}
}

void UChronosCameraShakePattern::Evaluate(FCameraShakePatternUpdateResult& OutResult) const
{
	const float Decay = Duration > 0.0f ? FMath::Clamp(1.0f - Elapsed / Duration, 0.0f, 1.0f) : 0.0f;
	// Frequencias diferentes por eixo para o movimento nao virar uma linha reta.
	const float Phase = UE_TWO_PI * Frequency * Elapsed;
	const float Main = FMath::Sin(Phase) * Decay;
	const float Second = FMath::Sin(Phase * 1.3f) * Decay;
	const float Third = FMath::Sin(Phase * 0.7f) * Decay;

	OutResult.Rotation = FRotator(RotationAmplitude.Pitch * Main, RotationAmplitude.Yaw * Second, RotationAmplitude.Roll * Third);
	OutResult.Location = FVector(LocationAmplitude.X * Third, LocationAmplitude.Y * Second, LocationAmplitude.Z * Main);
}

UChronosCameraShake::UChronosCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UChronosCameraShakePattern>(TEXT("RootShakePattern")))
{
}
