#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/ChronosPlayerCharacter.h"
#include "Chronos/ChronosComponent.h"
#include "Chronos/ChronosTimeSubsystem.h"
#include "Enemies/ChronosEnemyAIController.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosPatrolWaitTest, "ChronosEdge.Chronos.ScaledPatrolWait",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FChronosPatrolWaitTest::RunTest(const FString& Parameters)
{
	// Mundo com BeginPlay e tick de verdade, para cobrir o CustomTimeDilation do controller.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay(); // sem GameMode, ninguem mais chamaria

	UChronosTimeSubsystem* TimeSubsystem = World->GetSubsystem<UChronosTimeSubsystem>();
	AChronosPlayerCharacter* Player = World->SpawnActor<AChronosPlayerCharacter>();
	AChronosEnemyBase* Enemy = World->SpawnActor<AChronosEnemyBase>(FVector(500.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	AChronosEnemyAIController* Controller = Enemy ? Cast<AChronosEnemyAIController>(Enemy->GetController()) : nullptr;

	if (TestNotNull(TEXT("Subsistema"), TimeSubsystem) && TestNotNull(TEXT("Jogador"), Player)
		&& TestNotNull(TEXT("Controller do inimigo"), Controller))
	{
		constexpr float Step = 0.01f;

		// Passos ate a pausa terminar: o acumulador volta a zero (sem NavMesh, recomeca).
		auto CountSteps = [&]()
		{
			float Previous = Controller->GetWaitElapsed();
			for (int32 Count = 1; Count <= 1000; ++Count)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
				if (Controller->GetWaitElapsed() < Previous)
				{
					return Count;
				}
				Previous = Controller->GetWaitElapsed();
			}
			return -1;
		};

		CountSteps(); // alinha no inicio de uma pausa
		TestTrue(TEXT("1.5s reais sem Chronos"), FMath::Abs(CountSteps() - 150) <= 1);

		UChronosComponent* Chronos = Player->GetChronosComponent();
		Chronos->DrainRatePerSecond = 0.0f; // a barra cheia dura so 5s
		Chronos->AddChronos(100.0f);
		TestTrue(TEXT("Chronos ligado"), Chronos->TryActivate());

		TestEqual(TEXT("Inimigo registrado no BeginPlay"), TimeSubsystem->GetTimeScaleFor(Enemy), 0.3f);
		TestEqual(TEXT("Controller a 0.3"), Controller->CustomTimeDilation, 0.3f);
		TestEqual(TEXT("Jogador nao registrado"), TimeSubsystem->GetTimeScaleFor(Player), 1.0f);
		TestEqual(TEXT("Jogador a 1.0"), Player->CustomTimeDilation, 1.0f);
		TestTrue(TEXT("5.0s reais com Chronos"), FMath::Abs(CountSteps() - 500) <= 1);

		Enemy->Destroy();
		TestEqual(TEXT("Registro removido no EndPlay"), TimeSubsystem->GetTimeScaleFor(Enemy), 1.0f);
	}

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
