#include "UI/ChronosDebugHUD.h"

#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosCombatFeedbackSubsystem.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"

namespace
{
	/** Altura da barra do inimigo acima do centro da capsula, em cm. */
	constexpr float EnemyBarHeightOffset = 150.0f;
}

bool AChronosDebugHUD::IsViewBlocked(const UWorld& World, const FVector& From, const FVector& To,
	const AActor* Enemy, const ACharacter* Player)
{
	// A capsula do jogador ignora o canal Visibility, entao e testada direto no componente.
	FHitResult Hit;
	const FCollisionQueryParams PlayerParams(SCENE_QUERY_STAT(ChronosEnemyBarPlayer), false);
	if (Player && Player->GetCapsuleComponent()->LineTraceComponent(Hit, From, To, PlayerParams))
	{
		return true;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChronosEnemyBar), false, Enemy);
	Params.AddIgnoredActor(Player);
	return World.LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
}

void AChronosDebugHUD::DrawHUD()
{
	Super::DrawHUD();

	DrawEnemyBars();
	DrawFloatingTexts();

	const APawn* Pawn = GetOwningPawn();
	const UChronosComponent* Chronos = Pawn ? Pawn->FindComponentByClass<UChronosComponent>() : nullptr;
	if (!Chronos || Chronos->MaxChronos <= 0.0f)
	{
		return;
	}

	constexpr float BarX = 32.0f;
	constexpr float BarY = 32.0f;
	constexpr float BarWidth = 260.0f;
	constexpr float BarHeight = 20.0f;

	const float Current = Chronos->GetChronos();
	const bool bActive = Chronos->IsChronosActive();
	const bool bReady = Current >= Chronos->ActivationThreshold;

	const FLinearColor FillColor = bActive ? FLinearColor(0.1f, 0.85f, 1.0f)
		: bReady ? FLinearColor(0.45f, 0.65f, 1.0f)
		: FLinearColor(0.35f, 0.35f, 0.35f);

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), BarX, BarY, BarWidth, BarHeight);
	DrawRect(FillColor, BarX, BarY, BarWidth * FMath::Clamp(Current / Chronos->MaxChronos, 0.0f, 1.0f), BarHeight);

	// Marca do limiar de ativacao (50 de 100 no GDD).
	const float ThresholdX = BarX + BarWidth * FMath::Clamp(Chronos->ActivationThreshold / Chronos->MaxChronos, 0.0f, 1.0f);
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.6f), ThresholdX - 1.0f, BarY, 2.0f, BarHeight);

	// Arredonda para baixo: 49.9 nao pode aparecer como 50 enquanto ainda nao ativa.
	const FString Value = FString::Printf(TEXT("CHRONOS %d / %d"),
		FMath::FloorToInt(Current), FMath::RoundToInt(Chronos->MaxChronos));
	const FString State = bActive ? FString::Printf(TEXT("ATIVO (%.1fx)"), Chronos->TimeDilationFactor)
		: FString(bReady ? TEXT("PRONTO [Q]") : TEXT("CARREGANDO [K]"));

	UFont* Font = GEngine->GetSmallFont();
	DrawText(Value, FLinearColor::White, BarX, BarY + BarHeight + 14.0f, Font);
	DrawText(State, FillColor, BarX, BarY + BarHeight + 30.0f, Font);

	const UChronosCombatComponent* Combat = Pawn->FindComponentByClass<UChronosCombatComponent>();
	if (!Combat || Combat->MaxStamina <= 0.0f)
	{
		return;
	}

	// Barra fina de stamina logo abaixo da barra de Chronos.
	constexpr float StaminaY = BarY + BarHeight + 4.0f;
	constexpr float StaminaHeight = 6.0f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), BarX, StaminaY, BarWidth, StaminaHeight);
	DrawRect(FLinearColor(0.35f, 0.9f, 0.35f), BarX, StaminaY,
		BarWidth * FMath::Clamp(Combat->GetStamina() / Combat->MaxStamina, 0.0f, 1.0f), StaminaHeight);

	DrawText(FString::Printf(TEXT("HP %d / %d"), FMath::CeilToInt(Combat->GetHealth()), FMath::RoundToInt(Combat->MaxHealth)),
		FLinearColor::White, BarX, BarY + BarHeight + 46.0f, Font);

	constexpr float FeedbackDuration = 1.0f;
	if (Combat->GetTimeSinceLastEvent() < FeedbackDuration)
	{
		const TCHAR* Message = TEXT("");
		switch (Combat->GetLastEvent())
		{
		case EChronosCombatEvent::ComboHit: Message = TEXT("COMBO!"); break;
		case EChronosCombatEvent::PerfectParry: Message = TEXT("PARRY PERFEITO!"); break;
		case EChronosCombatEvent::PerfectDodge: Message = TEXT("ESQUIVA PERFEITA!"); break;
		case EChronosCombatEvent::Damaged: Message = TEXT("DANO"); break;
		case EChronosCombatEvent::Execution: Message = TEXT("FINALIZACAO!"); break;
		default: break;
		}
		DrawText(Message, FLinearColor::Yellow, BarX, BarY + BarHeight + 66.0f, Font, 1.5f);
	}
	if (Combat->GetTimeSinceStagger() < FeedbackDuration)
	{
		DrawText(TEXT("STAGGER"), FLinearColor(1.0f, 0.5f, 0.1f), BarX, BarY + BarHeight + 86.0f, Font, 1.5f);
	}
}

void AChronosDebugHUD::DrawEnemyBars()
{
	constexpr float Width = 90.0f;
	constexpr float HealthHeight = 8.0f;
	constexpr float PostureHeight = 5.0f;

	UFont* Font = GEngine->GetSmallFont();

	for (TActorIterator<AChronosEnemyBase> It(GetWorld()); It; ++It)
	{
		const AChronosEnemyBase* Enemy = *It;
		if (Enemy->IsDead() || !Enemy->WasRecentlyRendered(0.2f))
		{
			continue;
		}

		const FVector Anchor = Enemy->GetActorLocation() + FVector(0.0f, 0.0f, EnemyBarHeightOffset);
		const FVector Screen = Project(Anchor);
		if (Screen.Z <= 0.0f)
		{
			continue; // atras da camera
		}

		const float X = Screen.X - Width * 0.5f;
		const float Y = Screen.Y;

		// Testa o centro e as duas pontas da barra, para ela nao cobrir o jogador pela metade.
		bool bBlocked = false;
		for (const float ScreenX : { X, static_cast<float>(Screen.X), X + Width })
		{
			FVector RayOrigin, RayDirection;
			Deproject(ScreenX, Y + HealthHeight, RayOrigin, RayDirection);
			const FVector Point = RayOrigin + RayDirection * FVector::Dist(RayOrigin, Anchor);
			if (IsViewBlocked(*GetWorld(), RayOrigin, Point, Enemy, Cast<ACharacter>(GetOwningPawn())))
			{
				bBlocked = true;
				break;
			}
		}
		if (bBlocked)
		{
			continue;
		}
		const float HealthRatio = FMath::Clamp(Enemy->GetHealth() / Enemy->MaxHealth, 0.0f, 1.0f);
		const float PostureRatio = FMath::Clamp(Enemy->GetPosture() / Enemy->MaxPosture, 0.0f, 1.0f);

		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), X - 1.0f, Y - 1.0f, Width + 2.0f, HealthHeight + PostureHeight + 4.0f);
		DrawRect(FLinearColor(0.9f, 0.1f, 0.1f), X, Y, Width * HealthRatio, HealthHeight);
		DrawRect(FLinearColor(1.0f, 0.8f, 0.05f), X, Y + HealthHeight + 2.0f, Width * PostureRatio, PostureHeight);

		if (Enemy->IsStaggered())
		{
			DrawText(TEXT("STAGGER"), FLinearColor(1.0f, 0.5f, 0.1f), X, Y - 18.0f, Font);
		}
	}
}

void AChronosDebugHUD::DrawFloatingTexts()
{
	UChronosCombatFeedbackSubsystem* Feedback = GetWorld()->GetSubsystem<UChronosCombatFeedbackSubsystem>();
	if (!Feedback)
	{
		return;
	}

	UFont* Font = GEngine->GetMediumFont();

	for (const FChronosFloatingText& Item : Feedback->GetActiveTexts())
	{
		// Mesma altura das barras (o texto e publicado 100 cm acima do inimigo).
		const FVector Screen = Project(Item.Location + FVector(0.0f, 0.0f, EnemyBarHeightOffset - 100.0f));
		if (Screen.Z <= 0.0f)
		{
			continue;
		}

		// Cada tipo tem sua faixa, para o mesmo golpe nao empilhar textos.
		FVector2D Offset;
		FLinearColor Color;
		switch (Item.Kind)
		{
		case EChronosFloatingText::Damage: Offset = FVector2D(55.0f, 30.0f); Color = FLinearColor(1.0f, 0.25f, 0.2f); break;
		case EChronosFloatingText::Posture: Offset = FVector2D(-85.0f, 30.0f); Color = FLinearColor(1.0f, 0.85f, 0.1f); break;
		case EChronosFloatingText::Combo: Offset = FVector2D(-30.0f, -40.0f); Color = FLinearColor::White; break;
		case EChronosFloatingText::Parry: Offset = FVector2D(-30.0f, -62.0f); Color = FLinearColor(0.2f, 0.8f, 1.0f); break;
		case EChronosFloatingText::Stagger: Offset = FVector2D(55.0f, -5.0f); Color = FLinearColor(1.0f, 0.5f, 0.1f); break;
		}

		const float Age = FMath::Clamp(
			static_cast<float>(GetWorld()->GetTimeSeconds() - Item.StartTime) / UChronosCombatFeedbackSubsystem::TextLifetime, 0.0f, 1.0f);
		Color.A = 1.0f - Age * Age;

		DrawText(Item.Text, Color, Screen.X + Offset.X, Screen.Y + Offset.Y - 50.0f * Age, Font, 1.4f);
	}
}
