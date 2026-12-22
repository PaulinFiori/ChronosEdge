#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ChronosCombatFeedbackSubsystem.generated.h"

UENUM()
enum class EChronosFloatingText : uint8
{
	Damage,
	Posture,
	Combo,
	Parry,
	Stagger
};

struct FChronosFloatingText
{
	EChronosFloatingText Kind = EChronosFloatingText::Damage;
	FString Text;
	FVector Location = FVector::ZeroVector;
	double StartTime = 0.0;
};

/**
 * Textos de combate flutuantes. O gameplay publica e a HUD le; ficam aqui (e nao no inimigo)
 * para continuarem visiveis depois que o inimigo morre.
 */
UCLASS()
class CHRONOSEDGE_API UChronosCombatFeedbackSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Segundos do mundo que cada texto fica na tela. */
	static constexpr float TextLifetime = 0.6f;

	/** Publica um texto na posicao do ator, acima da cabeca. */
	static void Show(const AActor& Actor, EChronosFloatingText Kind, const FString& Text);

	/** Textos ainda vivos; os vencidos sao descartados aqui. */
	const TArray<FChronosFloatingText>& GetActiveTexts();

private:
	void RemoveExpired();

	TArray<FChronosFloatingText> Texts;
};
