#include "Combat/ChronosCombatFeedbackSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

void UChronosCombatFeedbackSubsystem::Show(const AActor& Actor, EChronosFloatingText Kind, const FString& Text)
{
	const UWorld* World = Actor.GetWorld();
	if (UChronosCombatFeedbackSubsystem* Feedback = World ? World->GetSubsystem<UChronosCombatFeedbackSubsystem>() : nullptr)
	{
		// Descarta aqui tambem, para nao acumular sem HUD.
		Feedback->RemoveExpired();
		Feedback->Texts.Add({ Kind, Text, Actor.GetActorLocation() + FVector(0.0f, 0.0f, 100.0f), World->GetTimeSeconds() });
	}
}

const TArray<FChronosFloatingText>& UChronosCombatFeedbackSubsystem::GetActiveTexts()
{
	RemoveExpired();
	return Texts;
}

void UChronosCombatFeedbackSubsystem::RemoveExpired()
{
	const double Now = GetWorld()->GetTimeSeconds();
	Texts.RemoveAll([Now](const FChronosFloatingText& Text) { return Now - Text.StartTime >= TextLifetime; });
}
