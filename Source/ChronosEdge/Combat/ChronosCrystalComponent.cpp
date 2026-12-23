#include "Combat/ChronosCrystalComponent.h"

void UChronosCrystalComponent::Equip(UChronosCrystalData* Crystal)
{
	if (Crystal)
	{
		Unequip(Crystal->Type);
		Equipped.Add(Crystal);
	}
}

void UChronosCrystalComponent::Unequip(EChronosCrystalType Type)
{
	Equipped.RemoveAll([Type](const UChronosCrystalData* Crystal) { return !Crystal || Crystal->Type == Type; });
}

UChronosCrystalData* UChronosCrystalComponent::GetEquipped(EChronosCrystalType Type) const
{
	for (UChronosCrystalData* Crystal : Equipped)
	{
		if (Crystal && Crystal->Type == Type)
		{
			return Crystal;
		}
	}
	return nullptr;
}

float UChronosCrystalComponent::GetPerfectParryChronosBonus() const
{
	const UChronosCrystalData* Crystal = GetEquipped(EChronosCrystalType::Temporal);
	return Crystal ? Crystal->PerfectParryChronosBonus : 0.0f;
}

int32 UChronosCrystalComponent::GetExtraAirDashes() const
{
	const UChronosCrystalData* Crystal = GetEquipped(EChronosCrystalType::Kinetic);
	return Crystal ? Crystal->ExtraAirDashes : 0;
}

float UChronosCrystalComponent::GetShieldDamageMultiplier() const
{
	const UChronosCrystalData* Crystal = GetEquipped(EChronosCrystalType::Rupture);
	return Crystal ? 1.0f + Crystal->ShieldDamageBonus : 1.0f;
}
