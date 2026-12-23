#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/ChronosPlayerCharacter.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Enemies/ChronosEnemyAIController.h"
#include "Enemies/ChronosEnemyRanged.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Enemies/ChronosProjectile.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"

namespace
{
	constexpr EAutomationTestFlags AITestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Jogador com PlayerController na origem (a IA procura o pawn dele) e um inimigo sem chao. */
	struct FAIWorld
	{
		UWorld* World = nullptr;
		AChronosPlayerCharacter* Player = nullptr;
		AChronosEnemyBase* Enemy = nullptr;
		AChronosEnemyAIController* Controller = nullptr;
		UChronosCombatComponent* Combat = nullptr;

		FAIWorld(TSubclassOf<AChronosEnemyBase> EnemyClass, float EnemyDistance)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->GetWorldSettings()->NotifyBeginPlay();

			Player = World->SpawnActor<AChronosPlayerCharacter>();
			APlayerController* PlayerController = World->SpawnActor<APlayerController>();
			PlayerController->Possess(Player);
			Player->GetCharacterMovement()->DisableMovement();
			Combat = Player->GetCombatComponent();

			Enemy = World->SpawnActor<AChronosEnemyBase>(EnemyClass, FVector(EnemyDistance, 0.0f, 0.0f), FRotator::ZeroRotator);
			Enemy->GetCharacterMovement()->DisableMovement();
			Controller = Cast<AChronosEnemyAIController>(Enemy->GetController());
		}

		~FAIWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** Avanca o mundo em passos de 10 ms. */
		void Advance(int32 Milliseconds)
		{
			for (int32 Elapsed = 0; Elapsed < Milliseconds; Elapsed += 10)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, 0.01f);
			}
		}

		/** Poe o jogador a Distance do inimigo, no eixo X. */
		void SetDistance(float Distance)
		{
			Player->SetActorLocation(Enemy->GetActorLocation() - FVector(Distance, 0.0f, 0.0f));
		}

		void ActivateChronos()
		{
			UChronosComponent* Chronos = Player->GetChronosComponent();
			Chronos->DrainRatePerSecond = 0.0f;
			Chronos->AddChronos(60.0f);
			Chronos->TryActivate();
		}

		AChronosProjectile* FindProjectile() const
		{
			TActorIterator<AChronosProjectile> It(World);
			return It ? *It : nullptr;
		}

		AChronosProjectile* SpawnProjectileAtPlayer(float Distance)
		{
			return World->SpawnActor<AChronosProjectile>(
				Player->GetActorLocation() + FVector(Distance, 0.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIAggroLeashTest, "ChronosEdge.AI.PatrolChaseAttackLeash", AITestFlags)
bool FAIAggroLeashTest::RunTest(const FString& Parameters)
{
	FAIWorld W(AChronosEnemyBase::StaticClass(), 1200.0f);
	if (!TestNotNull(TEXT("Controller"), W.Controller))
	{
		return false;
	}
	FVector Destination;

	W.Advance(500);
	TestFalse(TEXT("1200 cm: patrulha"), W.Controller->IsChasing());
	TestTrue(TEXT("Pausa de patrulha correndo"), W.Controller->GetWaitElapsed() > 0.0f);

	W.SetDistance(800.0f);
	W.Advance(20);
	TestTrue(TEXT("800 cm: persegue"), W.Controller->IsChasing());
	TestTrue(TEXT("Quer se aproximar"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	TestEqual(TEXT("Destino e o jogador"), Destination, W.Player->GetActorLocation());
	TestFalse(TEXT("Longe: nao ataca"), W.Enemy->IsAttacking());

	W.SetDistance(1300.0f);
	W.Advance(20);
	TestTrue(TEXT("Entre aggro e leash: segue perseguindo"), W.Controller->IsChasing());

	W.SetDistance(180.0f);
	W.Advance(20);
	TestTrue(TEXT("180 cm: telegrafa"), W.Enemy->IsAttacking());
	TestFalse(TEXT("No alcance: para"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	W.Advance(700);
	TestEqual(TEXT("Golpe conecta"), W.Combat->GetHealth(), 80.0f);

	W.SetDistance(1500.0f);
	W.Advance(20);
	TestFalse(TEXT("1500 cm: leash, volta a patrulhar"), W.Controller->IsChasing());
	W.Advance(500);
	TestTrue(TEXT("Pausa de patrulha de volta"), W.Controller->GetWaitElapsed() > 0.0f);

	W.SetDistance(1000.0f);
	W.Advance(20);
	TestFalse(TEXT("Fora do aggro nao volta a perseguir"), W.Controller->IsChasing());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIPauseTest, "ChronosEdge.AI.ChasePausedByAttackAndStagger", AITestFlags)
bool FAIPauseTest::RunTest(const FString& Parameters)
{
	FAIWorld W(AChronosEnemyBase::StaticClass(), 1200.0f);
	W.Enemy->bAutoAttack = false;

	TestTrue(TEXT("Stagger"), W.Enemy->ApplyPostureDamage(W.Enemy->MaxPosture));
	W.SetDistance(500.0f);
	W.Advance(100);
	TestFalse(TEXT("Atordoado nao detecta"), W.Controller->IsChasing());
	W.Advance(2000);
	TestTrue(TEXT("Recuperado, persegue"), W.Controller->IsChasing());

	TestTrue(TEXT("Ataque"), W.Enemy->StartTestAttack(W.Player));
	W.SetDistance(1500.0f);
	W.Advance(100);
	TestTrue(TEXT("Leash espera o ataque terminar"), W.Controller->IsChasing());
	W.Advance(600);
	TestFalse(TEXT("Depois do ataque, leash"), W.Controller->IsChasing());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSwordsmanBodyTest, "ChronosEdge.Enemies.SwordsmanBody", AITestFlags)
bool FSwordsmanBodyTest::RunTest(const FString& Parameters)
{
	UClass* Class = LoadClass<AChronosEnemyBase>(nullptr,
		TEXT("/Game/ChronosEdge/Enemies/BP_EnemyDummy.BP_EnemyDummy_C"));
	if (!TestNotNull(TEXT("BP_EnemyDummy"), Class))
	{
		return false;
	}
	FAIWorld W(Class, 2000.0f);
	const AChronosEnemyBase* Enemy = GetDefault<AChronosEnemyBase>(Class);
	USkeletalMesh* Mesh = Enemy->GetMesh()->GetSkeletalMeshAsset();
	if (!TestNotNull(TEXT("Malha do Espadachim"), Mesh))
	{
		return false;
	}
	TestEqual(TEXT("Malha nova"), Mesh->GetName(), FString(TEXT("SKM_Enemy")));
	const FBoxSphereBounds Bounds = Mesh->GetBounds();
	const float Feet = Enemy->GetMesh()->GetRelativeLocation().Z + Bounds.Origin.Z - Bounds.BoxExtent.Z;
	TestNearlyEqual(TEXT("Pes na base da capsula"), Feet,
		-Enemy->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - UCharacterMovementComponent::MIN_FLOOR_DIST, 1.0f);
	TestNotNull(TEXT("Katana"), Enemy->GetWeaponComponent()->GetStaticMesh().Get());
	TestTrue(TEXT("Socket da mao"), Enemy->GetMesh()->DoesSocketExist(TEXT("HandGrip_R")));
	TestTrue(TEXT("Montages"), Enemy->AttackMontage && Enemy->HitReactMontage && Enemy->StaggerMontage
		&& Enemy->DeathMontage);
	TestEqual(TEXT("Katana presa na mao"), W.Enemy->GetWeaponComponent()->GetAttachSocketName(),
		FName(TEXT("HandGrip_R")));

	// Morte: o corpo fica para a animacao, sem colisao, e some depois.
	TestTrue(TEXT("Morre"), W.Enemy->ApplyDamage(W.Enemy->MaxHealth));
	TestTrue(TEXT("Corpo permanece"), IsValid(W.Enemy));
	TestEqual(TEXT("Corpo sem colisao"), W.Enemy->GetCapsuleComponent()->GetCollisionEnabled(),
		ECollisionEnabled::NoCollision);
	W.Advance(4000);
	TestFalse(TEXT("Corpo removido"), IsValid(W.Enemy));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRangedBodyTest, "ChronosEdge.Enemies.RangedBody", AITestFlags)
bool FRangedBodyTest::RunTest(const FString& Parameters)
{
	FAIWorld W(AChronosEnemyRanged::StaticClass(), 2000.0f);
	const AChronosEnemyRanged* Enemy = GetDefault<AChronosEnemyRanged>();
	UStaticMeshComponent* Body = Enemy->GetBodyComponent();
	if (!TestNotNull(TEXT("Malha do Bottington"), Body->GetStaticMesh().Get()))
	{
		return false;
	}

	const FBox Bounds = Body->GetStaticMesh()->GetBoundingBox();
	TestEqual(TEXT("Pes na base da capsula"),
		Body->GetRelativeLocation().Z + Bounds.Min.Z * AChronosEnemyRanged::BodyScale,
		-static_cast<double>(Enemy->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()), 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAIRangedDistanceTest, "ChronosEdge.AI.RangedKeepsDistance", AITestFlags)
bool FAIRangedDistanceTest::RunTest(const FString& Parameters)
{
	FAIWorld W(AChronosEnemyRanged::StaticClass(), 2000.0f);
	TestEqual(TEXT("HP do Atirador"), W.Enemy->GetHealth(), 80.0f);
	FVector Destination;

	W.SetDistance(850.0f);
	TestTrue(TEXT("850 cm: aproxima"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	TestEqual(TEXT("Ate 650"), static_cast<float>(FVector::Dist(Destination, W.Player->GetActorLocation())), 650.0f, 1.0f);

	W.SetDistance(600.0f);
	TestFalse(TEXT("600 cm: parado"), W.Enemy->GetEngagementDestination(*W.Player, Destination));

	W.SetDistance(300.0f);
	TestTrue(TEXT("300 cm: recua"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	TestTrue(TEXT("Para longe do jogador"), FVector::Dist(Destination, W.Player->GetActorLocation()) > 600.0f
		&& Destination.X > W.Enemy->GetActorLocation().X);

	W.SetDistance(500.0f);
	TestTrue(TEXT("500 cm recuando: continua"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	W.SetDistance(620.0f);
	TestFalse(TEXT("620 cm: chegou, para"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	W.SetDistance(500.0f);
	TestFalse(TEXT("500 cm sem estar recuando: parado"), W.Enemy->GetEngagementDestination(*W.Player, Destination));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRangedShotTest, "ChronosEdge.Combat.RangedShotUnderChronos", AITestFlags)
bool FRangedShotTest::RunTest(const FString& Parameters)
{
	FAIWorld W(AChronosEnemyRanged::StaticClass(), 650.0f);
	W.ActivateChronos();

	// Telegrafia de 0.6 s a 0.3x = 2 s reais.
	W.Advance(1800);
	TestTrue(TEXT("1.8 s: ainda telegrafando"), W.Enemy->IsAttacking());
	TestNull(TEXT("Sem projetil antes da hora"), W.FindProjectile());
	W.Advance(300);
	AChronosProjectile* Projectile = W.FindProjectile();
	if (!TestNotNull(TEXT("Disparou"), Projectile))
	{
		return false;
	}
	TestEqual(TEXT("Projetil nasce a 0.3"), Projectile->CustomTimeDilation, 0.3f);

	// 1200 cm/s x 0.3 = 360 cm/s.
	const double Before = Projectile->GetActorLocation().X;
	W.Advance(500);
	TestEqual(TEXT("180 cm em 0.5 s"), static_cast<float>(Before - Projectile->GetActorLocation().X), 180.0f, 5.0f);

	W.Player->GetChronosComponent()->DeactivateChronos();
	TestEqual(TEXT("Volta a 1.0"), Projectile->CustomTimeDilation, 1.0f);
	W.Advance(600);
	TestEqual(TEXT("Dano do Atirador"), W.Combat->GetHealth(), 85.0f);
	TestNull(TEXT("Consumido no acerto"), W.FindProjectile());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProjectileDefenseTest, "ChronosEdge.Combat.ProjectileDodgeAndParry", AITestFlags)
bool FProjectileDefenseTest::RunTest(const FString& Parameters)
{
	FAIWorld W(AChronosEnemyRanged::StaticClass(), 3000.0f);

	AChronosProjectile* Dodged = W.SpawnProjectileAtPlayer(150.0f);
	TestTrue(TEXT("Esquiva"), W.Combat->Dodge());
	W.Advance(150);
	TestEqual(TEXT("Esquiva perfeita: sem dano"), W.Combat->GetHealth(), 100.0f);
	TestEqual(TEXT("+15 Chronos"), W.Player->GetChronosComponent()->GetChronos(), 15.0f);
	W.Advance(200);
	TestTrue(TEXT("Atravessa sem acertar depois"), IsValid(Dodged) && Dodged->GetActorLocation().X < -100.0);
	TestEqual(TEXT("HP intacto"), W.Combat->GetHealth(), 100.0f);

	W.SpawnProjectileAtPlayer(150.0f);
	W.Combat->StartParry();
	W.Advance(150);
	TestEqual(TEXT("Projetil nao e aparavel"), W.Combat->GetHealth(), 85.0f);
	return true;
}

#endif
