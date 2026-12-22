#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Enemies/ChronosProjectile.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags DashTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Cubo de 100 cm escalado, para chao e parede. */
	void SpawnBlock(FLockOnWorld& W, const FVector& Location, const FVector& Scale)
	{
		AStaticMeshActor* Block = W.World->SpawnActor<AStaticMeshActor>();
		Block->SetMobility(EComponentMobility::Movable);
		Block->GetStaticMeshComponent()->SetStaticMesh(
			LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Block->SetActorScale3D(Scale);
		Block->SetActorLocation(Location);
	}

	/** Mundo com chao e o jogador andando na origem, olhando para +X. */
	struct FDashWorld : FLockOnWorld
	{
		UChronosCombatComponent* Combat = nullptr;

		FDashWorld()
		{
			SpawnBlock(*this, FVector(0.0f, 0.0f, -140.0f), FVector(40.0f, 40.0f, 1.0f));
			Combat = Player->GetCombatComponent();
			// Sem isto o CharacterMovement espera os movimentos de um cliente de rede.
			PlayerController->SetAsLocalPlayerController();
			Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Advance(100);
		}

		/** Esquiva e devolve o deslocamento ao fim do DashDuration. */
		FVector DodgeAndMeasure()
		{
			const FVector Start = Player->GetActorLocation();
			Combat->Dodge();
			Advance(200);
			return Player->GetActorLocation() - Start;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashDirectionTest, "ChronosEdge.Dash.Direction", DashTestFlags)
bool FDashDirectionTest::RunTest(const FString& Parameters)
{
	{
		FDashWorld W;
		W.Player->AddMovementInput(FVector(0.0f, 1.0f, 0.0f));
		const FVector Moved = W.DodgeAndMeasure();
		TestEqual(TEXT("Com input: 400 cm na direcao dele"), static_cast<float>(Moved.Y), 400.0f, 20.0f);
		TestEqual(TEXT("Sem desvio para a frente"), static_cast<float>(Moved.X), 0.0f, 5.0f);
		TestEqual(TEXT("Continua no chao"), static_cast<float>(Moved.Z), 0.0f, 5.0f);
	}
	{
		FDashWorld W;
		TestEqual(TEXT("Sem input nem lock: para a frente"),
			static_cast<float>(W.DodgeAndMeasure().X), 400.0f, 20.0f);
	}
	{
		FDashWorld W;
		W.SpawnEnemy(600.0f, 0.0f);
		W.Advance(20);
		W.LockOn->ToggleLockOn();
		TestNotNull(TEXT("Travou"), W.LockOn->GetTarget());
		TestEqual(TEXT("Sem input, com lock: para longe do alvo"),
			static_cast<float>(W.DodgeAndMeasure().X), -400.0f, 20.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashLimitsTest, "ChronosEdge.Dash.Limits", DashTestFlags)
bool FDashLimitsTest::RunTest(const FString& Parameters)
{
	{
		FDashWorld W;
		W.Combat->TrySpendStamina(90.0f);
		const FVector Start = W.Player->GetActorLocation();
		TestFalse(TEXT("Sem stamina: recusada"), W.Combat->Dodge());
		W.Advance(200);
		TestTrue(TEXT("Sem stamina: nao anda"), W.Player->GetActorLocation().Equals(Start, 1.0));
	}
	{
		FDashWorld W;
		SpawnBlock(W, FVector(250.0f, 0.0f, 0.0f), FVector(1.0f, 10.0f, 4.0f));
		TestTrue(TEXT("Para na parede"), W.DodgeAndMeasure().X < 200.0);
	}
	{
		FDashWorld W;
		W.Combat->Dodge();
		W.Advance(50);
		W.Player->TogglePause();
		const FVector Paused = W.Player->GetActorLocation();
		W.Advance(300);
		TestTrue(TEXT("Parado na pausa"), W.Player->GetActorLocation().Equals(Paused, 0.1));
		W.Player->TogglePause();
		W.Advance(150);
		TestEqual(TEXT("Termina depois da pausa"), static_cast<float>(W.Player->GetActorLocation().X), 400.0f, 25.0f);
	}
	{
		FDashWorld W;
		W.Player->CustomTimeDilation = 0.5f;
		TestEqual(TEXT("Metade da escala: metade do caminho no mesmo tempo"),
			static_cast<float>(W.DodgeAndMeasure().X), 200.0f, 25.0f);
	}
	{
		FDashWorld W;
		W.Combat->Dodge();
		W.Advance(50);
		// A janela perfeita fechada deixa o golpe matar no meio de um dash longo.
		W.Combat->DodgeWindow = 0.0f;
		W.Combat->ReceiveHit(1000.0f, nullptr);
		const double DeathX = W.Player->GetActorLocation().X;
		W.Advance(200);
		TestEqual(TEXT("Morte corta o dash"), static_cast<float>(W.Player->GetActorLocation().X - DeathX), 0.0f, 1.0f);
		TestFalse(TEXT("Morto nao esquiva"), W.Combat->Dodge());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashPerfectDodgeTest, "ChronosEdge.Dash.PerfectDodgeAfterimage", DashTestFlags)
bool FDashPerfectDodgeTest::RunTest(const FString& Parameters)
{
	{
		FDashWorld W;
		AChronosEnemyBase* Enemy = W.SpawnEnemy(150.0f, 0.0f);
		W.Advance(20);
		W.LockOn->ToggleLockOn();
		TestTrue(TEXT("Telegrafando"), Enemy->StartTestAttack(W.Player));
		W.Advance(520);
		W.Combat->Dodge();
		W.Advance(150);
		TestTrue(TEXT("Saiu do alcance"), FVector::Dist2D(W.Player->GetActorLocation(), Enemy->GetActorLocation()) > 200.0);
		TestTrue(TEXT("Golpe na origem: Esquiva Perfeita"), W.Combat->GetLastEvent() == EChronosCombatEvent::PerfectDodge);
		TestEqual(TEXT("Sem dano"), W.Combat->GetHealth(), 100.0f);
	}
	{
		FDashWorld W;
		W.World->SpawnActor<AChronosProjectile>(FVector(150.0f, 0.0f, W.Player->GetActorLocation().Z),
			FRotator(0.0f, 180.0f, 0.0f));
		W.Player->AddMovementInput(FVector(0.0f, 1.0f, 0.0f));
		W.Combat->Dodge();
		W.Advance(150);
		TestTrue(TEXT("Saiu da linha do projetil"), W.Player->GetActorLocation().Y > 150.0);
		TestTrue(TEXT("Projetil na origem: Esquiva Perfeita"), W.Combat->GetLastEvent() == EChronosCombatEvent::PerfectDodge);
		TestEqual(TEXT("Um ganho so"), W.Player->GetChronosComponent()->GetChronos(), 15.0f);
	}
	return true;
}

#endif
