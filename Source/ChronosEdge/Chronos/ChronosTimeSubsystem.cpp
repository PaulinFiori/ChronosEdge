#include "Chronos/ChronosTimeSubsystem.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "UObject/UnrealType.h"

namespace
{
	const FName TimeAffectedInterfaceName(TEXT("BPI_TimeAffected_C"));
	const FName TimeDilationChangedName(TEXT("OnTimeDilationChanged"));

	bool ImplementsTimeAffectedInterface(const UClass* Class)
	{
		for (; Class; Class = Class->GetSuperClass())
		{
			for (const FImplementedInterface& Interface : Class->Interfaces)
			{
				if (Interface.Class && Interface.Class->GetFName() == TimeAffectedInterfaceName)
				{
					return true;
				}
			}
		}
		return false;
	}

	/**
	 * Chama BPI_TimeAffected::OnTimeDilationChanged(bActive, TimeDilation) por reflexao,
	 * sem o C++ depender do asset Blueprint.
	 */
	void NotifyBlueprintInterface(AActor& Actor, float TimeScale)
	{
		if (!ImplementsTimeAffectedInterface(Actor.GetClass()))
		{
			return;
		}

		UFunction* Function = Actor.FindFunction(TimeDilationChangedName);
		if (!Function)
		{
			return;
		}

		uint8* Params = static_cast<uint8*>(FMemory_Alloca_Aligned(Function->ParmsSize, Function->GetMinAlignment()));
		FMemory::Memzero(Params, Function->ParmsSize);

		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Params);

			if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(*It))
			{
				BoolProperty->SetPropertyValue_InContainer(Params, !FMath::IsNearlyEqual(TimeScale, 1.0f));
			}
			else if (const FNumericProperty* NumericProperty = CastField<FNumericProperty>(*It))
			{
				// "Float" em Blueprint e double na UE5.
				NumericProperty->SetFloatingPointPropertyValue(It->ContainerPtrToValuePtr<void>(Params), TimeScale);
			}
		}

		Actor.ProcessEvent(Function, Params);

		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Params);
		}
	}
}

void UChronosTimeSubsystem::RegisterActor(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	AffectedActors.Add(Actor);
	ApplyTimeScale(*Actor, AffectedTimeScale);
}

void UChronosTimeSubsystem::UnregisterActor(AActor* Actor)
{
	if (AffectedActors.Remove(Actor) > 0 && IsValid(Actor))
	{
		ApplyTimeScale(*Actor, 1.0f);
	}
}

void UChronosTimeSubsystem::SetAffectedTimeScale(float NewTimeScale)
{
	if (FMath::IsNearlyEqual(AffectedTimeScale, NewTimeScale))
	{
		return;
	}

	AffectedTimeScale = NewTimeScale;

	// Copia: a notificacao Blueprint pode registrar ou remover atores.
	for (const TWeakObjectPtr<AActor>& WeakActor : AffectedActors.Array())
	{
		if (AActor* Actor = WeakActor.Get())
		{
			ApplyTimeScale(*Actor, AffectedTimeScale);
		}
		else
		{
			AffectedActors.Remove(WeakActor);
		}
	}
}

float UChronosTimeSubsystem::GetTimeScaleFor(const AActor* Actor) const
{
	return AffectedActors.Contains(const_cast<AActor*>(Actor)) ? AffectedTimeScale : 1.0f;
}

void UChronosTimeSubsystem::ApplyTimeScale(AActor& Actor, float TimeScale) const
{
	Actor.CustomTimeDilation = TimeScale;

	if (const APawn* Pawn = Cast<APawn>(&Actor))
	{
		if (AController* Controller = Pawn->GetController())
		{
			Controller->CustomTimeDilation = TimeScale;
		}
	}

	NotifyBlueprintInterface(Actor, TimeScale);
}
