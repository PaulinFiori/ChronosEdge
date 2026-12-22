#pragma once

#include "CoreMinimal.h"
#include "ChronosFeedbackCue.generated.h"

/** Momentos que pedem audio, VFX ou tremor de camera. */
UENUM(BlueprintType)
enum class EChronosFeedbackCue : uint8
{
	LightHit,
	HeavyHit,
	PerfectParry,
	PerfectDodge,
	Stagger,
	Damaged,
	ChronosOn,
	ChronosOff,
	Grapple,
	/** Esquiva no chao ou dash aereo que saiu (a Perfeita tem o momento proprio). */
	Dodge
};
