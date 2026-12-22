#include "UI/ChronosDebugHUD.h"

#include "Chronos/ChronosComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"

void AChronosDebugHUD::DrawHUD()
{
	Super::DrawHUD();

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
	DrawText(Value, FLinearColor::White, BarX, BarY + BarHeight + 4.0f, Font);
	DrawText(State, FillColor, BarX, BarY + BarHeight + 20.0f, Font);
}
