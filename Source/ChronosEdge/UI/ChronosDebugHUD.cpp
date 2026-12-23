#include "UI/ChronosDebugHUD.h"

#include "Character/ChronosLockOnComponent.h"
#include "Character/ChronosPlayerCharacter.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosCombatFeedbackSubsystem.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UI/ChronosHUDWidget.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Misc/ScopeExit.h"

namespace
{
	/** Altura da barra do inimigo acima do centro da capsula, em cm. */
	constexpr float EnemyBarHeightOffset = 150.0f;

	/** A HUD UMG ja escreve os avisos de combate. */
	bool HasCombatFeedbackWidget(const APawn* Pawn)
	{
		const AChronosPlayerCharacter* Player = Cast<AChronosPlayerCharacter>(Pawn);
		return Player && Player->GetHUDWidget() && Player->GetHUDWidget()->CombatFeedbackText;
	}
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
	DrawLockOnMarker();
	DrawGrappleAim();
	DrawFloatingTexts();
	// Por ultimo na tela, mesmo se o pawn nao tiver as barras abaixo.
	ON_SCOPE_EXIT
	{
		DrawDeathOverlay();
		DrawPauseOverlay();
	};

	const APawn* Pawn = GetOwningPawn();
	if (!Pawn)
	{
		return;
	}

	const AChronosPlayerCharacter* Player = Cast<AChronosPlayerCharacter>(Pawn);
	const UChronosComponent* Chronos = Pawn->FindComponentByClass<UChronosComponent>();
	if ((!Player || !Player->GetHUDWidget()) && Chronos && Chronos->MaxChronos > 0.0f)
	{
		DrawPlayerBars(*Pawn, *Chronos);
	}

	const UChronosCombatComponent* Combat = Pawn->FindComponentByClass<UChronosCombatComponent>();
	if (Combat && !HasCombatFeedbackWidget(Pawn))
	{
		DrawCombatMessages(*Combat);
	}
}

namespace
{
	constexpr float BarX = 32.0f;
	constexpr float BarY = 32.0f;
	constexpr float BarWidth = 260.0f;
	constexpr float BarHeight = 20.0f;
}

void AChronosDebugHUD::DrawPlayerBars(const APawn& Pawn, const UChronosComponent& Chronos)
{
	const float Current = Chronos.GetChronos();
	const bool bActive = Chronos.IsChronosActive();
	const bool bReady = Current >= Chronos.ActivationThreshold;

	const FLinearColor FillColor = bActive ? FLinearColor(0.1f, 0.85f, 1.0f)
		: bReady ? FLinearColor(0.45f, 0.65f, 1.0f)
		: FLinearColor(0.35f, 0.35f, 0.35f);

	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), BarX, BarY, BarWidth, BarHeight);
	DrawRect(FillColor, BarX, BarY, BarWidth * FMath::Clamp(Current / Chronos.MaxChronos, 0.0f, 1.0f), BarHeight);

	// Marca do limiar de ativacao (50 de 100 no GDD).
	const float ThresholdX = BarX + BarWidth * FMath::Clamp(Chronos.ActivationThreshold / Chronos.MaxChronos, 0.0f, 1.0f);
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.6f), ThresholdX - 1.0f, BarY, 2.0f, BarHeight);

	// Arredonda para baixo: 49.9 nao pode aparecer como 50 enquanto ainda nao ativa.
	const FString Value = FString::Printf(TEXT("CHRONOS %d / %d"),
		FMath::FloorToInt(Current), FMath::RoundToInt(Chronos.MaxChronos));
	const FString State = bActive ? FString::Printf(TEXT("ATIVO (%.1fx)"), Chronos.TimeDilationFactor)
		: FString(bReady ? TEXT("PRONTO [E]") : TEXT("CARREGANDO [K]"));

	UFont* Font = GEngine->GetSmallFont();
	DrawText(Value, FLinearColor::White, BarX, BarY + BarHeight + 14.0f, Font);
	DrawText(State, FillColor, BarX, BarY + BarHeight + 30.0f, Font);

	const UChronosCombatComponent* Combat = Pawn.FindComponentByClass<UChronosCombatComponent>();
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

	if (const UGrappleComponent* Grapple = Pawn.FindComponentByClass<UGrappleComponent>())
	{
		// Arredonda para cima: nao pode mostrar 0.0s enquanto ainda recarrega.
		const float Remaining = Grapple->GetCooldownRemaining();
		const FString Text = Remaining > 0.0f
			? FString::Printf(TEXT("GRAPPLE: %.1fs"), FMath::CeilToFloat(Remaining * 10.0f) / 10.0f)
			: FString(TEXT("GRAPPLE: PRONTO"));
		DrawText(Text, Remaining > 0.0f ? FLinearColor(0.6f, 0.6f, 0.6f) : FLinearColor(0.35f, 0.9f, 0.35f),
			BarX, BarY + BarHeight + 62.0f, Font);
	}
}

void AChronosDebugHUD::DrawCombatMessages(const UChronosCombatComponent& Combat)
{
	UFont* Font = GEngine->GetSmallFont();
	constexpr float FeedbackDuration = 1.0f;
	if (Combat.GetTimeSinceLastEvent() < FeedbackDuration)
	{
		const TCHAR* Message = UChronosCombatComponent::GetEventMessage(Combat.GetLastEvent());
		DrawText(Message, FLinearColor::Yellow, BarX, BarY + BarHeight + 82.0f, Font, 1.5f);
	}
	if (Combat.GetTimeSinceStagger() < FeedbackDuration && Combat.GetLastEvent() != EChronosCombatEvent::PostureBreak)
	{
		DrawText(TEXT("STAGGER"), FLinearColor(1.0f, 0.5f, 0.1f), BarX, BarY + BarHeight + 102.0f, Font, 1.5f);
	}
}

bool AChronosDebugHUD::IsScreenSpanBlocked(float Left, float Right, float ScreenY, const FVector& Anchor,
	const AActor* Enemy) const
{
	for (const float ScreenX : { Left, (Left + Right) * 0.5f, Right })
	{
		FVector RayOrigin, RayDirection;
		Deproject(ScreenX, ScreenY, RayOrigin, RayDirection);
		const FVector Point = RayOrigin + RayDirection * FVector::Dist(RayOrigin, Anchor);
		if (IsViewBlocked(*GetWorld(), RayOrigin, Point, Enemy, Cast<ACharacter>(GetOwningPawn())))
		{
			return true;
		}
	}
	return false;
}

void AChronosDebugHUD::DrawLockOnMarker()
{
	const APawn* Pawn = GetOwningPawn();
	const UChronosLockOnComponent* LockOn = Pawn ? Pawn->FindComponentByClass<UChronosLockOnComponent>() : nullptr;
	const AChronosEnemyBase* Enemy = LockOn ? LockOn->GetTarget() : nullptr;
	if (!Enemy || Enemy->GetOverheadWidget() || !Enemy->WasRecentlyRendered(0.2f))
	{
		return;
	}

	const FVector Anchor = Enemy->GetActorLocation() + FVector(0.0f, 0.0f, EnemyBarHeightOffset);
	const FVector Screen = Project(Anchor);
	if (Screen.Z <= 0.0f)
	{
		return;
	}

	// Losango acima da barra de vida (e do aviso de STAGGER).
	constexpr float Size = 9.0f;
	const float X = Screen.X;
	const float Y = Screen.Y - 32.0f;
	if (IsScreenSpanBlocked(X - Size, X + Size, Y, Anchor, Enemy))
	{
		return;
	}

	const FLinearColor Color(0.1f, 0.95f, 1.0f);
	DrawLine(X, Y - Size, X + Size, Y, Color, 3.0f);
	DrawLine(X + Size, Y, X, Y + Size, Color, 3.0f);
	DrawLine(X, Y + Size, X - Size, Y, Color, 3.0f);
	DrawLine(X - Size, Y, X, Y - Size, Color, 3.0f);
}

void AChronosDebugHUD::DrawGrappleAim()
{
	const APawn* Pawn = GetOwningPawn();
	const UGrappleComponent* Grapple = Pawn ? Pawn->FindComponentByClass<UGrappleComponent>() : nullptr;
	const UChronosCombatComponent* Combat = Pawn ? Pawn->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	if (!Grapple || (Combat && Combat->IsDead()) || GetWorld()->IsPaused())
	{
		return;
	}

	AActor* Target = nullptr;
	const EChronosGrappleAim Aim = Grapple->GetAim(Target);
	const FLinearColor Color = Aim == EChronosGrappleAim::Ready ? FLinearColor(0.2f, 1.0f, 0.4f)
		: Aim == EChronosGrappleAim::OutOfRange ? FLinearColor(1.0f, 0.55f, 0.05f)
		: Aim == EChronosGrappleAim::NotReady ? FLinearColor(0.55f, 0.55f, 0.55f)
		: FLinearColor::White;

	// Ponto central com contorno, para aparecer contra o ceu.
	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f), CenterX - 4.0f, CenterY - 4.0f, 8.0f, 8.0f);
	DrawRect(Color, CenterX - 2.0f, CenterY - 2.0f, 4.0f, 4.0f);

	const FVector Screen = Target ? Project(Target->GetActorLocation()) : FVector::ZeroVector;
	if (!Target || Screen.Z <= 0.0f)
	{
		return;
	}

	constexpr float Size = 18.0f;
	const float X = Screen.X;
	const float Y = Screen.Y;
	DrawLine(X, Y - Size, X + Size, Y, Color, 3.0f);
	DrawLine(X + Size, Y, X, Y + Size, Color, 3.0f);
	DrawLine(X, Y + Size, X - Size, Y, Color, 3.0f);
	DrawLine(X - Size, Y, X, Y - Size, Color, 3.0f);

	if (Aim == EChronosGrappleAim::OutOfRange)
	{
		const float Meters = FVector::Dist(Pawn->GetActorLocation(), Target->GetActorLocation()) / 100.0f;
		const FString Text = FString::Printf(TEXT("LONGE  %.0f m"), FMath::CeilToFloat(Meters));
		UFont* Font = GEngine->GetMediumFont();
		float Width = 0.0f;
		float Height = 0.0f;
		GetTextSize(Text, Width, Height, Font);

		// Fundo escuro e sombra: o laranja sozinho some contra o ceu claro.
		const float TextX = X + Size + 8.0f;
		const float TextY = Y - Height * 0.5f;
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f), TextX - 5.0f, TextY - 3.0f, Width + 10.0f, Height + 6.0f);
		DrawText(Text, FLinearColor::Black, TextX + 1.0f, TextY + 1.0f, Font);
		DrawText(Text, Color, TextX, TextY, Font);
	}
}

void AChronosDebugHUD::DrawPauseOverlay()
{
	const AChronosPlayerCharacter* Player = Cast<AChronosPlayerCharacter>(GetOwningPawn());
	if (GetWorld()->IsPaused() && (!Player || !Player->GetPauseMenuWidget()))
	{
		DrawCenteredOverlay(TEXT("PAUSADO - [ESC] Retomar  (ou P)"), FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));
	}
}

void AChronosDebugHUD::DrawDeathOverlay()
{
	const APawn* Pawn = GetOwningPawn();
	const AChronosPlayerCharacter* Player = Cast<AChronosPlayerCharacter>(Pawn);
	if (Player && Player->GetDeathScreenWidget())
	{
		return;
	}
	const UChronosCombatComponent* Combat = Pawn ? Pawn->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	// Pausado, so o aviso de pausa: os dois textos ficariam um sobre o outro.
	if (Combat && Combat->IsDead() && !GetWorld()->IsPaused())
	{
		DrawCenteredOverlay(TEXT("VOCE MORREU - [R] Reiniciar Arena"), FLinearColor(0.25f, 0.0f, 0.0f, 0.55f));
	}
}

void AChronosDebugHUD::DrawCenteredOverlay(const FString& Text, const FLinearColor& Shade)
{
	UFont* Font = GEngine->GetLargeFont();
	constexpr float Scale = 1.5f;
	float Width = 0.0f;
	float Height = 0.0f;
	GetTextSize(Text, Width, Height, Font, Scale);

	DrawRect(Shade, 0.0f, 0.0f, Canvas->ClipX, Canvas->ClipY);
	DrawText(Text, FLinearColor::White, (Canvas->ClipX - Width) * 0.5f, (Canvas->ClipY - Height) * 0.5f, Font, Scale);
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
		if (Enemy->IsDead() || Enemy->GetOverheadWidget() || !Enemy->WasRecentlyRendered(0.2f))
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
		if (IsScreenSpanBlocked(X, X + Width, Y + HealthHeight, Anchor, Enemy))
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

	// Os numeros de dano continuam aqui; as palavras ja estao na HUD UMG.
	const bool bSkipWords = HasCombatFeedbackWidget(GetOwningPawn());

	for (const FChronosFloatingText& Item : Feedback->GetActiveTexts())
	{
		if (bSkipWords && Item.Kind != EChronosFloatingText::Damage && Item.Kind != EChronosFloatingText::Posture)
		{
			continue;
		}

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
