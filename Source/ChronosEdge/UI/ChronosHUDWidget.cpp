#include "UI/ChronosHUDWidget.h"

#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosWeaponComponent.h"
#include "Combat/ChronosWeaponData.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

namespace
{
	float ToPercent(float Current, float Max)
	{
		return Max > 0.0f ? FMath::Clamp(Current / Max, 0.0f, 1.0f) : 0.0f;
	}

	void SetBar(UProgressBar* Bar, float Percent)
	{
		if (Bar)
		{
			Bar->SetPercent(Percent);
		}
	}

	void SetLabel(UTextBlock* Label, const FString& Text)
	{
		if (Label)
		{
			Label->SetText(FText::FromString(Text));
		}
	}
}

void UChronosHUDWidget::BindToPlayer(UChronosCombatComponent* InCombat, UChronosComponent* InChronos,
	UGrappleComponent* InGrapple)
{
	if (UGrappleComponent* Previous = GrappleSource.Get())
	{
		Previous->OnCooldownStarted.RemoveDynamic(this, &UChronosHUDWidget::HandleCooldownStarted);
		Previous->OnCooldownEnded.RemoveDynamic(this, &UChronosHUDWidget::HandleCooldownEnded);
	}

	CombatSource = InCombat;
	ChronosSource = InChronos;
	GrappleSource = InGrapple;

	if (InGrapple)
	{
		InGrapple->OnCooldownStarted.AddUniqueDynamic(this, &UChronosHUDWidget::HandleCooldownStarted);
		InGrapple->OnCooldownEnded.AddUniqueDynamic(this, &UChronosHUDWidget::HandleCooldownEnded);
	}
	RefreshValues();
}

void UChronosHUDWidget::SetWeaponSource(UChronosWeaponComponent* InWeapons)
{
	WeaponSource = InWeapons;
	RefreshValues();
}

void UChronosHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshValues();
}

void UChronosHUDWidget::RefreshValues()
{
	if (const UChronosCombatComponent* Combat = CombatSource.Get())
	{
		Health = Combat->GetHealth();
		MaxHealth = Combat->MaxHealth;
		HealthPercent = ToPercent(Health, MaxHealth);
		Stamina = Combat->GetStamina();
		MaxStamina = Combat->MaxStamina;
		StaminaPercent = ToPercent(Stamina, MaxStamina);

		SetBar(HealthBar, HealthPercent);
		SetLabel(HealthText, FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Health), FMath::RoundToInt(MaxHealth)));
		SetBar(StaminaBar, StaminaPercent);
		SetLabel(StaminaText, FString::Printf(TEXT("%d / %d"), FMath::FloorToInt(Stamina), FMath::RoundToInt(MaxStamina)));
		RefreshCombatFeedback(*Combat);
	}

	if (const UChronosComponent* Source = ChronosSource.Get())
	{
		Chronos = Source->GetChronos();
		MaxChronos = Source->MaxChronos;
		ChronosPercent = ToPercent(Chronos, MaxChronos);
		bChronosActive = Source->IsChronosActive();
		bChronosReady = Chronos >= Source->ActivationThreshold;

		SetBar(ChronosBar, ChronosPercent);
		// Arredonda para baixo: 49.9 nao pode aparecer como 50 enquanto ainda nao ativa.
		SetLabel(ChronosText, FString::Printf(TEXT("%d / %d"), FMath::FloorToInt(Chronos), FMath::RoundToInt(MaxChronos)));
		SetLabel(ChronosStateText, bChronosActive ? TEXT("ATIVO") : bChronosReady ? TEXT("PRONTO") : TEXT("CARREGANDO"));
	}

	if (const UChronosWeaponComponent* Weapons = WeaponSource.Get())
	{
		const UChronosWeaponData* Weapon = Weapons->GetActiveWeapon();
		FString Label = Weapon ? TEXT("ARMA: ") + Weapon->DisplayName.ToString().ToUpper() : FString();
		const float Remaining = Weapons->GetSwapCooldownRemaining();
		if (Weapon && Remaining > 0.0f)
		{
			Label += FString::Printf(TEXT("  %.1fs"), FMath::CeilToFloat(Remaining * 10.0f) / 10.0f);
		}
		SetLabel(WeaponText, Label);
	}

	if (const UGrappleComponent* Grapple = GrappleSource.Get())
	{
		SetGrappleRemaining(Grapple->GetCooldownRemaining());
	}
}

void UChronosHUDWidget::RefreshCombatFeedback(const UChronosCombatComponent& Combat)
{
	if (!CombatFeedbackText)
	{
		return;
	}

	FString Message;
	float Age = FeedbackDuration;
	if (Combat.GetTimeSinceLastEvent() < FeedbackDuration)
	{
		Message = UChronosCombatComponent::GetEventMessage(Combat.GetLastEvent());
		if (!Message.IsEmpty())
		{
			Age = Combat.GetTimeSinceLastEvent();
		}
	}
	// O Stagger nao substitui o ultimo evento: o parry que o causou continua na linha de cima.
	if (Combat.GetTimeSinceStagger() < FeedbackDuration && Combat.GetLastEvent() != EChronosCombatEvent::PostureBreak)
	{
		Message += Message.IsEmpty() ? TEXT("STAGGER") : TEXT("\nSTAGGER");
		Age = FMath::Min(Age, Combat.GetTimeSinceStagger());
	}

	CombatFeedbackText->SetText(FText::FromString(Message));
	CombatFeedbackText->SetRenderOpacity(FMath::Clamp((FeedbackDuration - Age) / FeedbackFadeTime, 0.0f, 1.0f));
}

void UChronosHUDWidget::HandleCooldownStarted(float Duration)
{
	SetGrappleRemaining(Duration);
}

void UChronosHUDWidget::HandleCooldownEnded()
{
	SetGrappleRemaining(0.0f);
}

void UChronosHUDWidget::SetGrappleRemaining(float Remaining)
{
	GrappleCooldownRemaining = Remaining;
	// Arredonda para cima: nao pode mostrar 0.0s enquanto ainda recarrega.
	SetLabel(GrappleText, Remaining > 0.0f
		? FString::Printf(TEXT("GANCHO: %.1fs"), FMath::CeilToFloat(Remaining * 10.0f) / 10.0f)
		: FString(TEXT("GANCHO: PRONTO")));
}
