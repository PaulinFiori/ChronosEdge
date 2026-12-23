#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/ChronosCombatComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Tests/ChronosTestWorld.h"
#include "World/ChronosFallVolume.h"

namespace
{
	constexpr EAutomationTestFlags FallTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Plataforma de 10 x 10 m centrada na origem, sob os pes do jogador (meia altura 88). */
	void SpawnLedge(FLockOnWorld& W)
	{
		AStaticMeshActor* Floor = W.World->SpawnActor<AStaticMeshActor>(FVector(0.0f, 0.0f, -138.0f),
			FRotator::ZeroRotator);
		UStaticMeshComponent* Mesh = Floor->GetStaticMeshComponent();
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Floor->SetActorScale3D(FVector(10.0f, 10.0f, 1.0f));
	}

	AChronosFallVolume* SpawnVolume(FLockOnWorld& W)
	{
		return W.World->SpawnActor<AChronosFallVolume>(FVector(0.0f, 0.0f, -2000.0f), FRotator::ZeroRotator);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFallReturnTest, "ChronosEdge.Fall.PlayerReturnsToSafeGround", FallTestFlags)
bool FFallReturnTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	SpawnLedge(W);
	AChronosFallVolume* Volume = SpawnVolume(W);
	UCharacterMovementComponent* Movement = W.Player->GetCharacterMovement();

	Movement->SetMovementMode(MOVE_Walking);
	W.Player->SetActorLocation(FVector(100.0f, 0.0f, 0.0f));
	W.Advance(100);
	const FVector Safe = Volume->GetSafeLocation();
	TestEqual(TEXT("Guarda o ponto com chao em volta"), static_cast<float>(Safe.X), 100.0f, 1.0f);

	// A 50 cm da borda (500) nao ha margem.
	W.Player->SetActorLocation(FVector(450.0f, 0.0f, 0.0f));
	W.Advance(100);
	TestEqual(TEXT("Beirada nao vale"), static_cast<float>(Volume->GetSafeLocation().X), 100.0f, 1.0f);

	const float Health = W.Player->GetCombatComponent()->GetHealth();
	Movement->SetMovementMode(MOVE_Falling);
	Movement->Velocity = FVector(600.0f, 0.0f, -2000.0f);
	W.Player->SetActorLocation(FVector(400.0f, 0.0f, -2000.0f));

	TestTrue(TEXT("Voltou ao ponto seguro"), W.Player->GetActorLocation().Equals(Safe, 5.0f));
	TestTrue(TEXT("Sem velocidade"), Movement->Velocity.IsNearlyZero());
	TestEqual(TEXT("Sem dano"), W.Player->GetCombatComponent()->GetHealth(), Health);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFallEnemyTest, "ChronosEdge.Fall.EnemyDies", FallTestFlags)
bool FFallEnemyTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	SpawnVolume(W);
	AChronosEnemyBase* Enemy = W.SpawnEnemy(2000.0f, 0.0f);
	TestFalse(TEXT("Vivo fora da zona"), Enemy->IsDead());

	Enemy->SetActorLocation(FVector(0.0f, 0.0f, -2000.0f));
	TestTrue(TEXT("Morto na zona"), !IsValid(Enemy) || Enemy->IsDead());
	return true;
}

#endif
