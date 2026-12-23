#include "Combat/ChronosWeaponComponent.h"

#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosWeaponData.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace
{
	/** Folga para o erro de ponto flutuante do relogio do mundo. */
	constexpr double SwapTimeTolerance = 1.e-4;
}

void UChronosWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		WeaponMesh = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("WeaponMesh"));
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		WeaponMesh->SetGenerateOverlapEvents(false);
		WeaponMesh->SetupAttachment(Character->GetMesh(), HandSocket);
		WeaponMesh->RegisterComponent();
	}
	ApplyActiveWeapon();

	if (UChronosCombatComponent* Combat = GetOwner()->FindComponentByClass<UChronosCombatComponent>())
	{
		Combat->OnAttackSwing.AddUniqueDynamic(this, &UChronosWeaponComponent::PlaySwing);
	}
}

void UChronosWeaponComponent::PlaySwing(bool bHeavy, int32 ComboIndex)
{
	const UChronosWeaponData* Weapon = GetActiveWeapon();
	LastSwingMontage = !Weapon ? nullptr
		: bHeavy ? Weapon->HeavyMontage.Get()
		: Weapon->LightMontages.IsValidIndex(ComboIndex) ? Weapon->LightMontages[ComboIndex].Get() : nullptr;

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !LastSwingMontage || Character->PlayAnimMontage(LastSwingMontage, Weapon->MontagePlayRate) <= 0.0f)
	{
		return;
	}
	if (UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance())
	{
		Anim->Montage_SetPosition(LastSwingMontage, Weapon->MontageStartTime);
	}
}

void UChronosWeaponComponent::SetWeapon(int32 Slot, UChronosWeaponData* Weapon)
{
	if (Slot < 0 || Slot >= SlotCount)
	{
		return;
	}
	Loadout.SetNum(SlotCount);
	Loadout[Slot] = Weapon;
	if (Slot == ActiveSlot)
	{
		ApplyActiveWeapon();
	}
}

bool UChronosWeaponComponent::SwapWeapon()
{
	const UWorld* World = GetWorld();
	UChronosCombatComponent* Combat = GetOwner() ? GetOwner()->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	const int32 NextSlot = (ActiveSlot + 1) % SlotCount;
	if (!World || World->IsPaused() || !Combat || Combat->IsDead()
		|| !Loadout.IsValidIndex(NextSlot) || !Loadout[NextSlot]
		|| World->GetTimeSeconds() < SwapReadyTime - SwapTimeTolerance)
	{
		return false;
	}

	ActiveSlot = NextSlot;
	SwapReadyTime = World->GetTimeSeconds() + SwapCooldown;
	ApplyActiveWeapon();
	Combat->NotifyWeaponSwapped();
	return true;
}

UChronosWeaponData* UChronosWeaponComponent::GetActiveWeapon() const
{
	return Loadout.IsValidIndex(ActiveSlot) ? Loadout[ActiveSlot] : nullptr;
}

float UChronosWeaponComponent::GetSwapCooldownRemaining() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(0.0f, static_cast<float>(SwapReadyTime - World->GetTimeSeconds())) : 0.0f;
}

void UChronosWeaponComponent::ApplyActiveWeapon()
{
	const UChronosWeaponData* Weapon = GetActiveWeapon();
	if (WeaponMesh)
	{
		WeaponMesh->SetStaticMesh(Weapon ? Weapon->Mesh : nullptr);
		WeaponMesh->SetRelativeTransform(Weapon ? Weapon->GripOffset : FTransform::Identity);
	}

	UChronosCombatComponent* Combat = GetOwner() ? GetOwner()->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	if (Weapon && Combat)
	{
		Combat->ApplyWeapon(*Weapon);
	}
}
