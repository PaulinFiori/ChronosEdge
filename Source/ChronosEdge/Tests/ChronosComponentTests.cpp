#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Chronos/ChronosComponent.h"
#include "Chronos/ChronosTimeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
	constexpr EAutomationTestFlags ChronosTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	UChronosComponent* MakeChronos(float Value = 0.0f)
	{
		UChronosComponent* Chronos = NewObject<UChronosComponent>();
		Chronos->AddChronos(Value);
		return Chronos;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosActivationThresholdTest, "ChronosEdge.Chronos.ActivationThreshold", ChronosTestFlags)
bool FChronosActivationThresholdTest::RunTest(const FString& Parameters)
{
	UChronosComponent* Chronos = MakeChronos();
	TestEqual(TEXT("Barra comeca em 0"), Chronos->GetChronos(), 0.0f);

	Chronos->AddChronos(49.9f);
	TestFalse(TEXT("49.9 nao ativa"), Chronos->TryActivate());
	TestFalse(TEXT("Continua inativo"), Chronos->IsChronosActive());
	TestEqual(TEXT("Escala normal"), Chronos->GetChronosTimeScale(), 1.0f);

	Chronos = MakeChronos(50.0f);
	TestTrue(TEXT("50.0 ativa"), Chronos->TryActivate());
	TestEqual(TEXT("Sem custo de entrada"), Chronos->GetChronos(), 50.0f);
	TestEqual(TEXT("Escala 0.3"), Chronos->GetChronosTimeScale(), 0.3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosDrainTest, "ChronosEdge.Chronos.Drain", ChronosTestFlags)
bool FChronosDrainTest::RunTest(const FString& Parameters)
{
	// Passos de 10 ms: ainda ativo um passo antes do fim, desligado no passo final.
	const TPair<float, int32> Cases[] = { { 50.0f, 250 }, { 100.0f, 500 } };

	for (const TPair<float, int32>& Case : Cases)
	{
		UChronosComponent* Chronos = MakeChronos(Case.Key);
		Chronos->TryActivate();

		for (int32 Step = 0; Step < Case.Value - 1; ++Step)
		{
			Chronos->AdvanceChronos(0.01f);
		}
		TestTrue(FString::Printf(TEXT("%.0f: ativo um passo antes"), Case.Key), Chronos->IsChronosActive());

		Chronos->AdvanceChronos(0.01f);
		TestFalse(FString::Printf(TEXT("%.0f: desliga ao zerar"), Case.Key), Chronos->IsChronosActive());
		TestEqual(FString::Printf(TEXT("%.0f: barra zerada"), Case.Key), Chronos->GetChronos(), 0.0f);
	}

	UChronosComponent* Chronos = MakeChronos(100.0f);
	Chronos->TryActivate();
	Chronos->AdvanceChronos(1.0f);
	TestEqual(TEXT("20 pts/s"), Chronos->GetChronos(), 80.0f);

	Chronos->DrainRatePerSecond = 12.0f;
	Chronos->AdvanceChronos(1.0f);
	TestEqual(TEXT("Assistido 12 pts/s"), Chronos->GetChronos(), 68.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosGainLockTest, "ChronosEdge.Chronos.GainLockWhileActive", ChronosTestFlags)
bool FChronosGainLockTest::RunTest(const FString& Parameters)
{
	UChronosComponent* Chronos = MakeChronos(60.0f);
	Chronos->TryActivate();

	Chronos->AddChronos(25.0f);
	Chronos->AddChronosFromSource(EChronosGainSource::PerfectParry);
	TestEqual(TEXT("Sem ganho enquanto ativo"), Chronos->GetChronos(), 60.0f);

	Chronos->DeactivateChronos();
	Chronos->AddChronos(25.0f);
	TestEqual(TEXT("Ganho volta ao desligar"), Chronos->GetChronos(), 85.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosGainTest, "ChronosEdge.Chronos.GainSourcesAndMultiplier", ChronosTestFlags)
bool FChronosGainTest::RunTest(const FString& Parameters)
{
	const TPair<EChronosGainSource, float> Sources[] = {
		{ EChronosGainSource::ComboHit, 4.0f },
		{ EChronosGainSource::Execution, 10.0f },
		{ EChronosGainSource::PerfectDodge, 15.0f },
		{ EChronosGainSource::PerfectParry, 25.0f }
	};

	for (const float Multiplier : { 1.0f, 1.25f, 0.85f })
	{
		for (const TPair<EChronosGainSource, float>& Source : Sources)
		{
			UChronosComponent* Chronos = MakeChronos();
			Chronos->GainMultiplier = Multiplier;
			Chronos->AddChronosFromSource(Source.Key);
			TestEqual(FString::Printf(TEXT("Base %.0f x %.2f"), Source.Value, Multiplier),
				Chronos->GetChronos(), Source.Value * Multiplier);
		}

		UChronosComponent* Chronos = MakeChronos();
		Chronos->GainMultiplier = Multiplier;
		Chronos->AddChronos(500.0f);
		TestEqual(TEXT("Limitado a 100"), Chronos->GetChronos(), 100.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosToggleTest, "ChronosEdge.Chronos.ManualToggle", ChronosTestFlags)
bool FChronosToggleTest::RunTest(const FString& Parameters)
{
	UChronosComponent* Chronos = MakeChronos(100.0f);

	TestTrue(TEXT("Liga"), Chronos->ToggleChronos());
	Chronos->AdvanceChronos(1.0f);
	TestFalse(TEXT("Desliga"), Chronos->ToggleChronos());
	TestEqual(TEXT("Mantem o restante"), Chronos->GetChronos(), 80.0f);

	Chronos->AdvanceChronos(1.0f);
	TestEqual(TEXT("Sem dreno desligado"), Chronos->GetChronos(), 80.0f);

	TestTrue(TEXT("Religa com >= 50"), Chronos->ToggleChronos());
	Chronos->AdvanceChronos(2.0f);
	Chronos->ToggleChronos();
	TestFalse(TEXT("Nao religa com 40"), Chronos->ToggleChronos());
	TestEqual(TEXT("Barra intacta"), Chronos->GetChronos(), 40.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosWorldTimeScaleTest, "ChronosEdge.Chronos.WorldTimeScale", ChronosTestFlags)
bool FChronosWorldTimeScaleTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);

	UChronosTimeSubsystem* TimeSubsystem = World->GetSubsystem<UChronosTimeSubsystem>();
	AActor* Player = World->SpawnActor<AActor>();
	AActor* Enemy = World->SpawnActor<AActor>();
	TestNotNull(TEXT("Subsistema existe"), TimeSubsystem);

	if (TimeSubsystem && Player && Enemy)
	{
		UChronosComponent* Chronos = NewObject<UChronosComponent>(Player);
		Chronos->RegisterComponent();
		Chronos->AddChronos(100.0f);
		TimeSubsystem->RegisterActor(Enemy);

		Chronos->TryActivate();
		TestEqual(TEXT("Inimigo a 0.3"), Enemy->CustomTimeDilation, 0.3f);
		TestEqual(TEXT("Jogador a 1.0"), Player->CustomTimeDilation, 1.0f);

		AActor* Spawned = World->SpawnActor<AActor>();
		TimeSubsystem->RegisterActor(Spawned);
		TestEqual(TEXT("Spawn durante o Chronos nasce lento"), Spawned->CustomTimeDilation, 0.3f);
		TestEqual(TEXT("Fator para timers"), TimeSubsystem->GetTimeScaleFor(Enemy), 0.3f);
		TestEqual(TEXT("Nao registrado fica em 1.0"), TimeSubsystem->GetTimeScaleFor(Player), 1.0f);

		Chronos->DeactivateChronos();
		TestEqual(TEXT("Inimigo volta a 1.0"), Enemy->CustomTimeDilation, 1.0f);
		TestEqual(TEXT("Spawn volta a 1.0"), Spawned->CustomTimeDilation, 1.0f);
	}

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
