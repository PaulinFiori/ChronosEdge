#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Enemies/ChronosEnemyRanged.h"
#include "Engine/TargetPoint.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags GrappleTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	UGrappleComponent* AddGrapple(FLockOnWorld& W)
	{
		UGrappleComponent* Grapple = NewObject<UGrappleComponent>(W.Player);
		Grapple->RegisterComponent();
		Grapple->bDrawDebug = false;
		return Grapple;
	}

	template <typename TActor = AActor>
	TActor* SpawnAnchor(FLockOnWorld& W, const FVector& Location)
	{
		TActor* Anchor = W.World->SpawnActor<TActor>();
		if (!Anchor->GetRootComponent())
		{
			USceneComponent* Root = NewObject<USceneComponent>(Anchor);
			Anchor->SetRootComponent(Root);
			Root->RegisterComponent();
		}
		Anchor->SetActorLocation(Location);
		return Anchor;
	}

	float PlanarDistance(const FLockOnWorld& W, const AActor& Other)
	{
		return FVector::Dist2D(W.Player->GetActorLocation(), Other.GetActorLocation());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrapplePointTest, "ChronosEdge.Grapple.Point", GrappleTestFlags)
bool FGrapplePointTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	AActor* Anchor = SpawnAnchor(W, FVector(800.0f, 0.0f, 200.0f));
	W.Advance(20);

	TestNull(TEXT("Sem tag nem classe: nada"), Grapple->FindBestGrappleTarget());
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	TestTrue(TEXT("Com a tag"), Grapple->FindBestGrappleTarget() == Anchor);
	// LaunchCharacter nao faz nada com o movimento desativado.
	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	TestTrue(TEXT("Dispara"), Grapple->TryGrapple());
	TestTrue(TEXT("Lanca o jogador"), W.Player->GetCharacterMovement()->PendingLaunchVelocity.X > 0.0f);

	// Os BP_GrapplePoint da arena nao tem a tag: valem pela classe.
	Anchor->Destroy();
	Grapple->GrapplePointClass = ATargetPoint::StaticClass();
	ATargetPoint* Untagged = SpawnAnchor<ATargetPoint>(W, FVector(800.0f, 0.0f, 200.0f));
	TestTrue(TEXT("Pela classe, sem tag"), Grapple->FindBestGrappleTarget() == Untagged);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrapplePullMeleeTest, "ChronosEdge.Grapple.PullMelee", GrappleTestFlags)
bool FGrapplePullMeleeTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	AChronosEnemyBase* Enemy = W.SpawnEnemy(800.0f, 0.0f);
	W.Advance(20);

	TestTrue(TEXT("Telegrafando"), Enemy->StartTestAttack(W.Player));
	TestTrue(TEXT("Puxa sem lock, pela mira"), Grapple->TryGrapple());
	TestTrue(TEXT("Sendo puxado"), Enemy->IsBeingPulled());
	TestFalse(TEXT("Ataque interrompido"), Enemy->IsAttacking());
	TestFalse(TEXT("Nao ataca puxado"), Enemy->StartTestAttack(W.Player));
	TestTrue(TEXT("Jogador nao e lancado"), W.Player->GetCharacterMovement()->PendingLaunchVelocity.IsZero());

	W.Advance(500);
	TestFalse(TEXT("Chegou"), Enemy->IsBeingPulled());
	TestEqual(TEXT("Para a 180 cm"), PlanarDistance(W, *Enemy), 180.0f, 2.0f);
	W.Advance(400);
	TestFalse(TEXT("Mini-stagger acabou"), Enemy->IsInterrupted());
	TestNull(TEXT("Perto demais: nao puxa de novo"), Grapple->FindEnemyPullTarget());
	TestFalse(TEXT("Sem ponto, o gancho falha"), Grapple->TryGrapple());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrapplePullRangedTest, "ChronosEdge.Grapple.PullRangedUnderChronos", GrappleTestFlags)
bool FGrapplePullRangedTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	AChronosEnemyRanged* Enemy = W.World->SpawnActor<AChronosEnemyRanged>(FVector(900.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Enemy->GetCharacterMovement()->DisableMovement();
	Enemy->bAutoAttack = false;
	// Ponto de gancho bem no centro da mira: o lock-on tem prioridade sobre ele.
	AActor* Anchor = SpawnAnchor(W, FVector(1200.0f, 0.0f, 200.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));

	UChronosComponent* Chronos = W.Player->GetChronosComponent();
	Chronos->DrainRatePerSecond = 0.0f;
	Chronos->AddChronos(100.0f);
	TestTrue(TEXT("Chronos ligado"), Chronos->TryActivate());
	W.LockOn->ToggleLockOn();
	W.Advance(20);

	TestTrue(TEXT("Puxa o travado"), Grapple->TryGrapple());
	TestTrue(TEXT("Sendo puxado"), Enemy->IsBeingPulled());
	W.Advance(100);
	// 1600 cm/s x 0.3 x 0.1 s.
	TestEqual(TEXT("Puxao na escala do Chronos"), static_cast<float>(Enemy->GetActorLocation().X), 852.0f, 5.0f);
	W.Advance(1500);
	TestFalse(TEXT("Chegou"), Enemy->IsBeingPulled());
	TestEqual(TEXT("Para a 180 cm"), PlanarDistance(W, *Enemy), 180.0f, 2.0f);
	TestTrue(TEXT("Lock continua"), W.LockOn->GetTarget() == Enemy);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrappleAimPriorityTest, "ChronosEdge.Grapple.AimPriority", GrappleTestFlags)
bool FGrappleAimPriorityTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	Grapple->bRequireLineOfSight = false;
	AChronosEnemyBase* Enemy = W.SpawnEnemy(800.0f, 250.0f);
	AActor* Anchor = SpawnAnchor(W, FVector(900.0f, 0.0f, 100.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	W.Advance(20);

	TestTrue(TEXT("Ponto mais centrado: dispara"), Grapple->TryGrapple());
	TestFalse(TEXT("Inimigo fica"), Enemy->IsBeingPulled());

	Anchor->SetActorLocation(FVector(900.0f, -350.0f, 100.0f));
	Enemy->SetActorLocation(FVector(800.0f, 0.0f, 0.0f));
	TestTrue(TEXT("Inimigo mais centrado: dispara"), Grapple->TryGrapple());
	TestTrue(TEXT("Inimigo puxado"), Enemy->IsBeingPulled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlayerDeathTest, "ChronosEdge.Combat.PlayerDeath", GrappleTestFlags)
bool FPlayerDeathTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	AChronosEnemyBase* Enemy = W.SpawnEnemy(600.0f, 0.0f);
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	Combat->OnPlayerDied.AddDynamic(W.Listener.Get(), &UChronosTestListener::HandlePlayerDied);
	UChronosComponent* Chronos = W.Player->GetChronosComponent();
	Chronos->AddChronos(100.0f);
	TestTrue(TEXT("Chronos ligado"), Chronos->TryActivate());
	W.LockOn->ToggleLockOn();
	W.Advance(20);

	TestFalse(TEXT("Vivo nao reinicia"), W.Player->RestartArena());
	Combat->ReceiveHit(Combat->MaxHealth - 1.0f, Enemy);
	TestFalse(TEXT("Com 1 de HP esta vivo"), Combat->IsDead());
	Combat->ReceiveHit(50.0f, Enemy);

	TestTrue(TEXT("Morto"), Combat->IsDead());
	TestEqual(TEXT("HP zero"), Combat->GetHealth(), 0.0f);
	TestFalse(TEXT("Lock-on solto"), W.LockOn->IsLockedOn());
	TestFalse(TEXT("Olhar liberado"), W.PlayerController->IsLookInputIgnored());
	TestTrue(TEXT("Movimento bloqueado"), W.PlayerController->IsMoveInputIgnored());
	TestFalse(TEXT("Nao pula"), W.Player->CanJump());
	TestFalse(TEXT("Chronos desligado"), Chronos->IsChronosActive());
	TestFalse(TEXT("Chronos nao religa"), Chronos->TryActivate());
	TestFalse(TEXT("Nao ataca"), Combat->LightAttack());
	TestFalse(TEXT("Golpe nao conecta"), Combat->ApplyLightHit(Enemy));
	TestFalse(TEXT("Nao apara"), Combat->StartParry());
	TestFalse(TEXT("Nao esquiva"), Combat->Dodge());
	TestFalse(TEXT("Sem gancho"), Grapple->TryGrapple());
	TestFalse(TEXT("Inimigo nao e puxado"), Enemy->IsBeingPulled());
	W.LockOn->ToggleLockOn();
	TestFalse(TEXT("Nao trava de novo"), W.LockOn->IsLockedOn());
	TestTrue(TEXT("Golpe no morto e ignorado"), Combat->ReceiveHit(10.0f, Enemy) == EChronosHitResult::Ignored);
	TestEqual(TEXT("Morre uma vez so"), W.Listener->Deaths, 1);
	return true;
}

#endif
