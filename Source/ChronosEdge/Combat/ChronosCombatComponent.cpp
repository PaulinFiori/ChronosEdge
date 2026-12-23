#include "Combat/ChronosCombatComponent.h"

#include "Character/ChronosLockOnComponent.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatFeedbackSubsystem.h"
#include "Combat/ChronosCrystalComponent.h"
#include "Combat/ChronosWeaponData.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

namespace
{
	/** Folga para o erro de ponto flutuante do relogio do mundo. */
	constexpr double TimeTolerance = 1.e-4;

	const FName DashSourceName(TEXT("ChronosDash"));
}

UChronosCombatComponent::UChronosCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bWantsInitializeComponent = true;
}

void UChronosCombatComponent::InitializeComponent()
{
	Super::InitializeComponent();
	CurrentHealth = MaxHealth;
	CurrentStamina = MaxStamina;
}

void UChronosCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bInHitstop && Now() >= HitstopEndTime - TimeTolerance)
	{
		EndHitstop();
	}

	// So conta a parte do frame que ja passou da pausa. Usa o delta do mundo, nao o dilatado.
	const double SinceDelay = Now() - LastStaminaSpendTime - StaminaRegenDelay;
	const double RegenSeconds = FMath::Min<double>(GetWorld()->GetDeltaSeconds(), SinceDelay);
	if (RegenSeconds > 0.0)
	{
		CurrentStamina = FMath::Min(MaxStamina, CurrentStamina + StaminaRegenPerSecond * static_cast<float>(RegenSeconds));
	}
}

bool UChronosCombatComponent::LightAttack()
{
	if (!TryStartSwing(LightAttackStaminaCost, LightAttackCooldown))
	{
		return false;
	}
	OnAttackSwing.Broadcast(false, GetComboStep() % ComboStepCount);
	return ApplyLightHit(FindMeleeTarget());
}

bool UChronosCombatComponent::HeavyAttack()
{
	// Uma arma lenta nao pode ter o pesado mais rapido que o leve.
	if (!TryStartSwing(HeavyAttackStaminaCost, FMath::Max(HeavyAttackCooldown, LightAttackCooldown)))
	{
		return false;
	}
	OnAttackSwing.Broadcast(true, 0);
	return ApplyHeavyHit(FindMeleeTarget());
}

bool UChronosCombatComponent::IsSwingReady() const
{
	return Now() >= AttackReadyTime - TimeTolerance;
}

bool UChronosCombatComponent::TryStartSwing(float StaminaCost, float Cooldown)
{
	if (!GetOwner() || bIsDead || !IsSwingReady() || !TrySpendStamina(StaminaCost))
	{
		return false;
	}
	AttackReadyTime = Now() + Cooldown;
	return true;
}

AChronosEnemyBase* UChronosCombatComponent::FindMeleeTarget() const
{
	const AActor* Owner = GetOwner();
	const FVector Start = Owner->GetActorLocation();
	const FVector End = Start + Owner->GetActorForwardVector() * FMath::Max(0.0f, AttackRange - AttackRadius);

	TArray<FHitResult> Hits;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ChronosMeleeAttack), false, Owner);
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(AttackRadius), QueryParams);

	AChronosEnemyBase* Target = nullptr;
	for (const FHitResult& Hit : Hits)
	{
		AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(Hit.GetActor());
		if (Enemy && !Enemy->IsDead()
			&& (!Target || FVector::DistSquared(Start, Enemy->GetActorLocation()) < FVector::DistSquared(Start, Target->GetActorLocation())))
		{
			Target = Enemy;
		}
	}
	return Target;
}

bool UChronosCombatComponent::ApplyLightHit(AChronosEnemyBase* Target)
{
	if (bIsDead || !IsValid(Target) || Target->IsDead())
	{
		return false;
	}

	const bool bCombo = GetComboStep() > 0;
	ComboStep = bCombo ? ComboStep % ComboStepCount + 1 : 1;
	ComboDeadline = Now() + LightAttackCooldown + ComboWindow;

	if (bCombo)
	{
		Report(EChronosCombatEvent::ComboHit);
		UChronosCombatFeedbackSubsystem::Show(*Target, EChronosFloatingText::Combo, TEXT("COMBO!"));
		GainChronos(EChronosGainSource::ComboHit);
	}

	OnFeedbackCue.Broadcast(EChronosFeedbackCue::LightHit, Target->GetActorLocation());
	DamagePosture(*Target, LightPostureDamage);
	ApplyHitstop(HitstopDuration, Target);

	if (Target->ApplyDamage(ScaleDamageFor(*Target,
		LightAttackDamage * (bCombo ? ComboDamageMultiplier : 1.0f) * ConsumeSwapBonus())))
	{
		Report(EChronosCombatEvent::Execution);
		GainChronos(EChronosGainSource::Execution);
	}
	return true;
}

bool UChronosCombatComponent::ApplyHeavyHit(AChronosEnemyBase* Target)
{
	if (bIsDead || !IsValid(Target) || Target->IsDead())
	{
		return false;
	}

	ComboDeadline = Never;
	ComboStep = 0;
	// Lido antes da postura: o golpe que quebra nao leva o bonus.
	const bool bFinisher = Target->IsStaggered();
	OnFeedbackCue.Broadcast(EChronosFeedbackCue::HeavyHit, Target->GetActorLocation());
	const bool bBrokePosture = DamagePosture(*Target, HeavyPostureDamage);
	Report(bFinisher ? EChronosCombatEvent::Finisher
		: bBrokePosture ? EChronosCombatEvent::PostureBreak : EChronosCombatEvent::HeavyHit);
	ApplyHitstop(HeavyHitstopDuration, Target);

	if (Target->ApplyDamage(ScaleDamageFor(*Target,
		HeavyAttackDamage * (bFinisher ? FinisherDamageMultiplier : 1.0f) * ConsumeSwapBonus())))
	{
		// O aviso de finalizador vale mais que o de finalizacao.
		if (!bFinisher)
		{
			Report(EChronosCombatEvent::Execution);
		}
		GainChronos(EChronosGainSource::Execution);
	}
	return true;
}

int32 UChronosCombatComponent::GetComboStep() const
{
	return Now() <= ComboDeadline + TimeTolerance ? ComboStep : 0;
}

void UChronosCombatComponent::ApplyWeapon(const UChronosWeaponData& Weapon)
{
	LightAttackDamage = Weapon.LightDamage;
	HeavyAttackDamage = Weapon.HeavyDamage;
	LightPostureDamage = Weapon.LightPostureDamage;
	HeavyPostureDamage = Weapon.HeavyPostureDamage;
	AttackRange = Weapon.AttackRange;
	LightAttackCooldown = Weapon.AttackCooldown;
}

float UChronosCombatComponent::ConsumeSwapBonus()
{
	const float Multiplier = bSwapBonusPending ? SwapDamageMultiplier : 1.0f;
	bSwapBonusPending = false;
	return Multiplier;
}

const TCHAR* UChronosCombatComponent::GetEventMessage(EChronosCombatEvent Event)
{
	switch (Event)
	{
	case EChronosCombatEvent::ComboHit: return TEXT("COMBO!");
	case EChronosCombatEvent::PerfectParry: return TEXT("PARRY PERFEITO!");
	case EChronosCombatEvent::PerfectDodge: return TEXT("ESQUIVA PERFEITA!");
	case EChronosCombatEvent::Damaged: return TEXT("DANO");
	case EChronosCombatEvent::Execution: return TEXT("FINALIZACAO!");
	case EChronosCombatEvent::HeavyHit: return TEXT("GOLPE PESADO!");
	case EChronosCombatEvent::Finisher: return TEXT("FINALIZADOR!");
	case EChronosCombatEvent::PostureBreak: return TEXT("POSTURA QUEBRADA!");
	default: return TEXT("");
	}
}

bool UChronosCombatComponent::StartParry()
{
	if (bIsDead || Now() < ParryReadyTime - TimeTolerance)
	{
		return false;
	}
	ParryStartTime = Now();
	ParryReadyTime = Now() + ParryCooldown;
	DodgeStartTime = Never;
	return true;
}

bool UChronosCombatComponent::Dodge()
{
	if (bIsDead)
	{
		return false;
	}

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const bool bInAir = Character && Character->GetCharacterMovement()->IsFalling();

	if (bInAir)
	{
		// Sem janela perfeita: o GDD so a define para a esquiva no chao.
		const UChronosCrystalComponent* Crystals = FindCrystals();
		const int32 MaxAirDashes = 1 + (Crystals ? Crystals->GetExtraAirDashes() : 0);
		if (AirDashesUsed >= MaxAirDashes || !TrySpendStamina(AirDashStaminaCost))
		{
			return false;
		}
		++AirDashesUsed;
		StartDash(true);
		OnFeedbackCue.Broadcast(EChronosFeedbackCue::Dodge, GetOwner()->GetActorLocation());
		return true;
	}

	if (!TrySpendStamina(GroundDodgeStaminaCost))
	{
		return false;
	}
	DodgeStartTime = Now();
	ParryStartTime = Never;
	DodgeOrigin = GetOwner()->GetActorLocation();
	StartDash(false);
	OnFeedbackCue.Broadcast(EChronosFeedbackCue::Dodge, DodgeOrigin);
	return true;
}

FVector UChronosCombatComponent::GetDashDirection() const
{
	const AActor* Owner = GetOwner();
	if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		// O input deste frame pode ainda nao ter sido consumido pelo movimento.
		FVector Input = Pawn->GetPendingMovementInputVector();
		if (Input.IsNearlyZero())
		{
			Input = Pawn->GetLastMovementInputVector();
		}
		if (!Input.GetSafeNormal2D().IsZero())
		{
			return Input.GetSafeNormal2D();
		}
	}

	const UChronosLockOnComponent* LockOn = Owner->FindComponentByClass<UChronosLockOnComponent>();
	if (const AChronosEnemyBase* Target = LockOn ? LockOn->GetTarget() : nullptr)
	{
		const FVector Away = (Owner->GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
		if (!Away.IsZero())
		{
			return Away;
		}
	}
	return Owner->GetActorForwardVector().GetSafeNormal2D();
}

void UChronosCombatComponent::StartDash(bool bInAir)
{
	StopDash();

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || DashDistance <= 0.0f || DashDuration <= 0.0f)
	{
		return;
	}

	// Root motion: o CharacterMovement cuida de colisao, pausa e CustomTimeDilation.
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	const TSharedPtr<FRootMotionSource_ConstantForce> Dash = MakeShared<FRootMotionSource_ConstantForce>();
	Dash->InstanceName = DashSourceName;
	Dash->AccumulateMode = ERootMotionAccumulateMode::Override;
	Dash->Priority = 500;
	Dash->Force = GetDashDirection() * (DashDistance / DashDuration);
	Dash->Duration = DashDuration;
	// Sem isto o personagem sairia do dash deslizando na velocidade dele.
	Dash->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	Dash->FinishVelocityParams.ClampVelocity = Movement->MaxWalkSpeed;
	if (!bInAir)
	{
		// No chao, a gravidade e o pulo continuam valendo (cair de uma borda, pular no meio).
		// No ar o dash e reto.
		Dash->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	}
	Movement->ApplyRootMotionSource(Dash);
}

void UChronosCombatComponent::StopDash()
{
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->RemoveRootMotionSource(DashSourceName);
		// Esquivar, morrer ou cair no vao tambem solta o gancho.
		Character->GetCharacterMovement()->RemoveRootMotionSource(UGrappleComponent::PullSourceName);
	}
}

bool UChronosCombatComponent::GetDodgeAfterimage(FVector& OutLocation) const
{
	if (bIsDead || !IsWindowOpen(DodgeStartTime, GetDodgeWindowSeconds()))
	{
		return false;
	}
	OutLocation = DodgeOrigin;
	return true;
}

EChronosHitResult UChronosCombatComponent::ReceiveHit(float Damage, AChronosEnemyBase* Attacker, bool bCanBeParried)
{
	if (bIsDead)
	{
		return EChronosHitResult::Ignored;
	}

	if (bCanBeParried && IsWindowOpen(ParryStartTime, bUseWindowAssist ? AssistParryWindow : ParryWindow))
	{
		ParryReadyTime = Never;
		Report(EChronosCombatEvent::PerfectParry);
		GainChronos(EChronosGainSource::PerfectParry);
		const UChronosCrystalComponent* Crystals = FindCrystals();
		if (UChronosComponent* Chronos = GetOwner()->FindComponentByClass<UChronosComponent>(); Chronos && Crystals)
		{
			Chronos->AddChronos(Crystals->GetPerfectParryChronosBonus());
		}
		if (IsValid(Attacker))
		{
			UChronosCombatFeedbackSubsystem::Show(*Attacker, EChronosFloatingText::Parry, TEXT("PARRY!"));
		}
		// Faisca entre os dois; sem atacante, no jogador.
		const FVector OwnerLocation = GetOwner()->GetActorLocation();
		OnFeedbackCue.Broadcast(EChronosFeedbackCue::PerfectParry,
			IsValid(Attacker) ? (OwnerLocation + Attacker->GetActorLocation()) * 0.5f : OwnerLocation);
		if (IsValid(Attacker))
		{
			DamagePosture(*Attacker, ParryPostureDamage);
		}
		ApplyHitstop(ParryHitstopDuration, Attacker);
		return EChronosHitResult::Parried;
	}

	if (IsWindowOpen(DodgeStartTime, GetDodgeWindowSeconds()))
	{
		Report(EChronosCombatEvent::PerfectDodge);
		GainChronos(EChronosGainSource::PerfectDodge);
		OnFeedbackCue.Broadcast(EChronosFeedbackCue::PerfectDodge, GetOwner()->GetActorLocation());
		return EChronosHitResult::PerfectDodged;
	}

	CurrentHealth = FMath::Max(0.0f, CurrentHealth - FMath::Max(0.0f, Damage));
	Report(EChronosCombatEvent::Damaged);
	OnFeedbackCue.Broadcast(EChronosFeedbackCue::Damaged, GetOwner()->GetActorLocation());
	if (CurrentHealth <= 0.0f)
	{
		bIsDead = true;
		StopDash();
		OnPlayerDied.Broadcast();
	}
	return EChronosHitResult::Damaged;
}

double UChronosCombatComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

float UChronosCombatComponent::TimeSince(double Time) const
{
	return static_cast<float>(Now() - Time);
}

bool UChronosCombatComponent::IsWindowOpen(double StartTime, float Window) const
{
	return Now() - StartTime <= Window + TimeTolerance;
}

bool UChronosCombatComponent::TrySpendStamina(float Cost)
{
	if (Cost <= 0.0f)
	{
		return true;
	}
	if (CurrentStamina < Cost)
	{
		return false;
	}

	CurrentStamina -= Cost;
	LastStaminaSpendTime = Now();
	return true;
}

bool UChronosCombatComponent::DamagePosture(AChronosEnemyBase& Enemy, float Amount)
{
	if (!Enemy.ApplyPostureDamage(Amount))
	{
		return false;
	}
	LastStaggerTime = Now();
	OnCombatEvent.Broadcast(EChronosCombatEvent::Stagger);
	OnFeedbackCue.Broadcast(EChronosFeedbackCue::Stagger, Enemy.GetActorLocation());
	return true;
}

void UChronosCombatComponent::GainChronos(EChronosGainSource Source) const
{
	// A trava de ganho com o Chronos ligado fica no proprio UChronosComponent.
	if (UChronosComponent* Chronos = GetOwner() ? GetOwner()->FindComponentByClass<UChronosComponent>() : nullptr)
	{
		Chronos->AddChronosFromSource(Source);
	}
}

const UChronosCrystalComponent* UChronosCombatComponent::FindCrystals() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UChronosCrystalComponent>() : nullptr;
}

float UChronosCombatComponent::ScaleDamageFor(const AChronosEnemyBase& Target, float Damage) const
{
	const UChronosCrystalComponent* Crystals = FindCrystals();
	return Target.bHasShield && Crystals ? Damage * Crystals->GetShieldDamageMultiplier() : Damage;
}

void UChronosCombatComponent::Report(EChronosCombatEvent Event)
{
	LastEvent = Event;
	LastEventTime = Now();
	OnCombatEvent.Broadcast(Event);
}

void UChronosCombatComponent::ApplyHitstop(float Duration, AChronosEnemyBase* Enemy)
{
	if (Duration <= 0.0f || !GetOwner())
	{
		return;
	}

	bInHitstop = true;
	HitstopEndTime = FMath::Max(HitstopEndTime, Now() + Duration);
	GetOwner()->CustomTimeDilation = AChronosEnemyBase::HitstopTimeDilation;

	if (IsValid(Enemy) && !Enemy->IsDead())
	{
		Enemy->ApplyHitstop(Duration);
	}
}

void UChronosCombatComponent::EndHitstop()
{
	bInHitstop = false;

	const UChronosComponent* Chronos = GetOwner()->FindComponentByClass<UChronosComponent>();
	GetOwner()->CustomTimeDilation = Chronos && Chronos->IsChronosActive() ? Chronos->PlayerTimeDilation : 1.0f;
}
