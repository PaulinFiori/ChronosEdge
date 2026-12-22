#include "Chronos/ChronosComponent.h"

#include "Combat/ChronosCombatComponent.h"
#include "Chronos/ChronosTimeSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
	/** Folga para o erro de ponto flutuante acumulado no dreno e nos multiplicadores. */
	constexpr float ChronosTolerance = 1.e-3f;
}

UChronosComponent::UChronosComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UChronosComponent::BeginPlay()
{
	Super::BeginPlay();
	SetChronosValue(InitialChronos);
}

void UChronosComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DeactivateChronos();
	Super::EndPlay(EndPlayReason);
}

void UChronosComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Delta do mundo: o hitstop dilata o dono e nao pode pausar o dreno.
	AdvanceChronos(GetWorld()->GetDeltaSeconds());
}

bool UChronosComponent::TryActivate()
{
	const UChronosCombatComponent* Combat = GetOwner() ? GetOwner()->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	if (Combat && Combat->IsDead())
	{
		return false;
	}

	if (bIsChronosActive || CurrentChronos <= 0.0f || CurrentChronos < ActivationThreshold - ChronosTolerance)
	{
		return false;
	}

	SetChronosActive(true);
	return true;
}

void UChronosComponent::DeactivateChronos()
{
	if (bIsChronosActive)
	{
		SetChronosActive(false);
	}
}

bool UChronosComponent::ToggleChronos()
{
	if (bIsChronosActive)
	{
		DeactivateChronos();
	}
	else
	{
		TryActivate();
	}
	return bIsChronosActive;
}

void UChronosComponent::AddChronos(float Amount)
{
	if (bIsChronosActive || Amount <= 0.0f)
	{
		return;
	}

	SetChronosValue(CurrentChronos + Amount * GainMultiplier);
}

void UChronosComponent::AddChronosFromSource(EChronosGainSource Source)
{
	switch (Source)
	{
	case EChronosGainSource::ComboHit:
		AddChronos(ComboHitGain);
		break;
	case EChronosGainSource::Execution:
		AddChronos(ExecutionGain);
		break;
	case EChronosGainSource::PerfectDodge:
		AddChronos(PerfectDodgeGain);
		break;
	case EChronosGainSource::PerfectParry:
		AddChronos(PerfectParryGain);
		break;
	}
}

void UChronosComponent::AdvanceChronos(float DeltaSeconds)
{
	if (!bIsChronosActive || DeltaSeconds <= 0.0f)
	{
		return;
	}

	const float Remaining = CurrentChronos - DrainRatePerSecond * DeltaSeconds;
	SetChronosValue(Remaining <= ChronosTolerance ? 0.0f : Remaining);

	if (CurrentChronos <= 0.0f)
	{
		DeactivateChronos();
	}
}

void UChronosComponent::SetChronosValue(float NewValue)
{
	const float Clamped = FMath::Clamp(NewValue, 0.0f, MaxChronos);
	if (Clamped != CurrentChronos)
	{
		CurrentChronos = Clamped;
		OnChronosValueChanged.Broadcast(CurrentChronos, MaxChronos);
	}
}

void UChronosComponent::SetChronosActive(bool bNewActive)
{
	bIsChronosActive = bNewActive;

	if (AActor* Owner = GetOwner())
	{
		Owner->CustomTimeDilation = bIsChronosActive ? PlayerTimeDilation : 1.0f;
	}

	if (const UWorld* World = GetWorld())
	{
		if (UChronosTimeSubsystem* TimeSubsystem = World->GetSubsystem<UChronosTimeSubsystem>())
		{
			TimeSubsystem->SetAffectedTimeScale(GetChronosTimeScale());
		}
	}

	OnChronosStateChanged.Broadcast(bIsChronosActive, GetChronosTimeScale());
}
