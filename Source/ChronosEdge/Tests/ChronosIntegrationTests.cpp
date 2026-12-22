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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChronosPatrolDilationTest, "ChronosEdge.Chronos.PatrolWaitCustomDilation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FChronosPatrolDilationTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay();

	UChronosTimeSubsystem* TimeSubsystem = World->GetSubsystem<UChronosTimeSubsystem>();
	AChronosEnemyBase* Enemy = World->SpawnActor<AChronosEnemyBase>();
	AChronosEnemyAIController* Controller = Enemy ? Cast<AChronosEnemyAIController>(Enemy->GetController()) : nullptr;

	if (TestNotNull(TEXT("Subsistema"), TimeSubsystem) && TestNotNull(TEXT("Controller do inimigo"), Controller))
	{
		constexpr float Step = 0.01f;

		auto Tick = [&]()
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, Step);
		};

		// Passos ate o acumulador voltar a zero (sem NavMesh, a pausa recomeca).
		auto CountSteps = [&]()
		{
			float Previous = Controller->GetWaitElapsed();
			for (int32 Count = 1; Count <= 3000; ++Count)
			{
				Tick();
				if (Controller->GetWaitElapsed() < Previous)
				{
					return Count;
				}
				Previous = Controller->GetWaitElapsed();
			}
			return -1;
		};

		CountSteps(); // alinha no inicio de uma pausa
		const int32 NormalSteps = CountSteps();
		TestTrue(TEXT("1.5s reais a 1.0"), FMath::Abs(NormalSteps - 150) <= 1);

		// So o Pawn dilatado.
		Enemy->CustomTimeDilation = 0.25f;
		TestTrue(TEXT("6.0s reais com o Pawn a 0.25"), FMath::Abs(CountSteps() - 600) <= 2);

		// Caminho do Chronos: Pawn e controller a 0.25, sem aplicar o fator duas vezes.
		Enemy->CustomTimeDilation = 1.0f;
		TimeSubsystem->SetAffectedTimeScale(0.25f);
		TestEqual(TEXT("Controller a 0.25"), Controller->CustomTimeDilation, 0.25f);
		TestTrue(TEXT("6.0s reais com Chronos a 0.25"), FMath::Abs(CountSteps() - 600) <= 2);
		TimeSubsystem->SetAffectedTimeScale(1.0f);

		// Ataque e stagger congelam o acumulador sem zera-lo.
		auto CheckFrozen = [&](const TCHAR* What)
		{
			const float Before = Controller->GetWaitElapsed();
			for (int32 Index = 0; Index < 10; ++Index)
			{
				Tick();
			}
			TestEqual(What, Controller->GetWaitElapsed(), Before);
		};

		for (int32 Index = 0; Index < 30; ++Index)
		{
			Tick();
		}
		TestTrue(TEXT("Pausa em andamento"), Controller->GetWaitElapsed() > 0.0f);

		TestTrue(TEXT("Ataque iniciado"), Enemy->StartTestAttack(Enemy));
		CheckFrozen(TEXT("Congelado no ataque"));
		TestTrue(TEXT("Ainda atacando"), Enemy->IsAttacking());

		TestTrue(TEXT("Stagger iniciado"), Enemy->ApplyPostureDamage(Enemy->MaxPosture));
		CheckFrozen(TEXT("Congelado no stagger"));
		TestTrue(TEXT("Ainda atordoado"), Enemy->IsStaggered());
	}

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
