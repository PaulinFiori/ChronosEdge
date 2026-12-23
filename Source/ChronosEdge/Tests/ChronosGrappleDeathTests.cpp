#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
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
	// Sem isto o CharacterMovement espera os movimentos de um cliente de rede.
	W.PlayerController->SetAsLocalPlayerController();
	TestTrue(TEXT("Dispara"), Grapple->TryGrapple());
	TestTrue(TEXT("Puxa o jogador"), Grapple->IsPulling());
	W.Advance(100);
	TestTrue(TEXT("Anda rumo ao ponto"), W.Player->GetActorLocation().X > 100.0f);

	// Os BP_GrapplePoint da arena nao tem a tag: valem pela classe.
	Anchor->Destroy();
	Grapple->GrapplePointClass = ATargetPoint::StaticClass();
	ATargetPoint* Untagged = SpawnAnchor<ATargetPoint>(W, FVector(800.0f, 0.0f, 200.0f));
	TestTrue(TEXT("Pela classe, sem tag"), Grapple->FindBestGrappleTarget() == Untagged);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrappleAimStateTest, "ChronosEdge.Grapple.AimState", GrappleTestFlags)
bool FGrappleAimStateTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	AActor* Target = nullptr;
	W.Advance(20);
	TestTrue(TEXT("Nada na mira"), Grapple->GetAim(Target) == EChronosGrappleAim::None);

	AActor* Anchor = SpawnAnchor(W, FVector(2100.0f, 0.0f, 200.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	TestTrue(TEXT("Alem dos 18 m"), Grapple->GetAim(Target) == EChronosGrappleAim::OutOfRange);
	TestTrue(TEXT("Aponta qual"), Target == Anchor);

	Anchor->SetActorLocation(FVector(800.0f, 0.0f, 200.0f));
	TestTrue(TEXT("No alcance"), Grapple->GetAim(Target) == EChronosGrappleAim::Ready);

	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	TestTrue(TEXT("Dispara"), Grapple->TryGrapple());
	TestTrue(TEXT("Em recarga"), Grapple->GetAim(Target) == EChronosGrappleAim::NotReady);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrappleDirectPullTest, "ChronosEdge.Grapple.DirectPull", GrappleTestFlags)
bool FGrappleDirectPullTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	Grapple->GrappleCooldown = 0.0f;
	W.PlayerController->SetAsLocalPlayerController();
	const FVector Far(1600.0f, 0.0f, 500.0f);
	AActor* Anchor = SpawnAnchor(W, Far);
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	W.Advance(20);

	// 1676 cm a 1600 cm/s: chega em 1,05 s, do limite do alcance.
	TestTrue(TEXT("Dispara"), Grapple->TryGrapple());
	W.Advance(100);
	const UStaticMeshComponent* Cable = Grapple->GetCableComponent();
	TestTrue(TEXT("Cabo a vista na puxada"), Cable && !Cable->bHiddenInGame);
	W.Advance(970);
	TestFalse(TEXT("Soltou"), Grapple->IsPulling());
	TestTrue(TEXT("Cabo some ao soltar"), Cable && Cable->bHiddenInGame);
	TestTrue(TEXT("Chegou ao ponto"), W.Player->GetActorLocation().Equals(Far, 30.0f));
	TestTrue(TEXT("Sem embalo para a frente"),
		FMath::IsNearlyZero(W.Player->GetCharacterMovement()->Velocity.X, 1.0));

	W.Player->SetActorLocation(FVector::ZeroVector);
	TestTrue(TEXT("Dispara de novo"), Grapple->TryGrapple());
	W.Advance(100);
	W.Player->GetCombatComponent()->StopDash();
	TestFalse(TEXT("A esquiva ou a morte soltam o gancho"), Grapple->IsPulling());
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
	TestFalse(TEXT("Jogador nao e puxado"), Grapple->IsPulling());

	W.Advance(500);
	TestFalse(TEXT("Chegou"), Enemy->IsBeingPulled());
	TestEqual(TEXT("Para a 180 cm"), PlanarDistance(W, *Enemy), 180.0f, 2.0f);
	W.Advance(1600);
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
	W.Advance(2100);

	Anchor->SetActorLocation(FVector(900.0f, -350.0f, 100.0f));
	Enemy->SetActorLocation(FVector(800.0f, 0.0f, 0.0f));
	TestTrue(TEXT("Inimigo mais centrado: dispara"), Grapple->TryGrapple());
	TestTrue(TEXT("Inimigo puxado"), Enemy->IsBeingPulled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrappleStaminaTest, "ChronosEdge.Grapple.StaminaCost", GrappleTestFlags)
bool FGrappleStaminaTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	Grapple->GrappleCooldown = 0.0f;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	AActor* Anchor = SpawnAnchor(W, FVector(800.0f, 0.0f, 200.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	W.Advance(20);

	TestEqual(TEXT("Custo do GDD"), Grapple->GrappleStaminaCost, 15.0f);
	TestTrue(TEXT("Ponto: dispara"), Grapple->TryGrapple());
	TestEqual(TEXT("Ponto: gasta 15"), Combat->GetStamina(), Combat->MaxStamina - 15.0f);

	// Sobra 10: menos que o custo.
	TestTrue(TEXT("Esvazia"), Combat->TrySpendStamina(Combat->GetStamina() - 10.0f));
	W.Player->GetCombatComponent()->StopDash();
	TestFalse(TEXT("Ponto: sem stamina"), Grapple->TryGrapple());
	TestFalse(TEXT("Nao puxa"), Grapple->IsPulling());
	TestEqual(TEXT("Nao gasta"), Combat->GetStamina(), 10.0f);

	Anchor->Destroy();
	AChronosEnemyBase* Enemy = W.SpawnEnemy(800.0f, 0.0f);
	W.Advance(20);
	Grapple->GrappleCooldown = 2.0f;
	TestFalse(TEXT("Puxao: sem stamina"), Grapple->TryGrapple());
	TestFalse(TEXT("Inimigo fica"), Enemy->IsBeingPulled());
	TestFalse(TEXT("Falha nao inicia recarga"), Grapple->IsOnCooldown());

	// Passa a pausa de 0,6 s e regenera acima de 15.
	W.Advance(1000);
	const float Before = Combat->GetStamina();
	TestTrue(TEXT("Puxao: dispara"), Grapple->TryGrapple());
	TestEqual(TEXT("Puxao: gasta 15"), Combat->GetStamina(), Before - 15.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrappleCooldownTest, "ChronosEdge.Grapple.Cooldown", GrappleTestFlags)
bool FGrappleCooldownTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = AddGrapple(W);
	Grapple->OnCooldownStarted.AddDynamic(W.Listener.Get(), &UChronosTestListener::HandleCooldownStarted);
	Grapple->OnCooldownEnded.AddDynamic(W.Listener.Get(), &UChronosTestListener::HandleCooldownEnded);
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	AActor* Anchor = SpawnAnchor(W, FVector(800.0f, 0.0f, 200.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	W.Advance(20);

	TestFalse(TEXT("Comeca pronto"), Grapple->IsOnCooldown());
	TestTrue(TEXT("Ponto: dispara"), Grapple->TryGrapple());
	TestEqual(TEXT("Recarga de 2 s"), Grapple->GetCooldownRemaining(), 2.0f, 0.001f);
	TestEqual(TEXT("Evento de inicio"), W.Listener->CooldownStarts, 1);
	TestEqual(TEXT("Duracao no evento"), W.Listener->LastCooldown, 2.0f);
	const float Stamina = Combat->GetStamina();
	TestFalse(TEXT("Ponto: em recarga"), Grapple->TryGrapple());
	TestEqual(TEXT("Recarga nao gasta stamina"), Combat->GetStamina(), Stamina);

	// Chronos e dilatacao do jogador nao mudam a recarga: ela corre em tempo real.
	UChronosComponent* Chronos = W.Player->GetChronosComponent();
	Chronos->DrainRatePerSecond = 0.0f;
	Chronos->AddChronos(100.0f);
	TestTrue(TEXT("Chronos ligado"), Chronos->TryActivate());
	W.Player->CustomTimeDilation = 0.5f;
	W.Advance(1000);
	TestEqual(TEXT("Metade da recarga"), Grapple->GetCooldownRemaining(), 1.0f, 0.03f);
	W.Advance(900);
	TestFalse(TEXT("Ponto: ainda em recarga aos 1,9 s"), Grapple->TryGrapple());
	TestEqual(TEXT("Sem evento de fim ainda"), W.Listener->CooldownEnds, 0);
	W.Advance(150);
	TestFalse(TEXT("Recarregado"), Grapple->IsOnCooldown());
	TestEqual(TEXT("Evento de fim"), W.Listener->CooldownEnds, 1);
	TestTrue(TEXT("Ponto: liberado"), Grapple->TryGrapple());

	// O mesmo com o puxao de inimigo.
	W.Advance(2100);
	Anchor->Destroy();
	AChronosEnemyBase* Enemy = W.SpawnEnemy(800.0f, 0.0f);
	W.Advance(20);
	TestTrue(TEXT("Puxao: dispara"), Grapple->TryGrapple());
	TestTrue(TEXT("Puxao inicia recarga"), Grapple->IsOnCooldown());
	W.Advance(1900);
	Enemy->SetActorLocation(FVector(800.0f, 0.0f, 0.0f));
	TestNotNull(TEXT("Ha alvo para puxar"), Grapple->FindEnemyPullTarget());
	TestFalse(TEXT("Puxao: em recarga aos 1,9 s"), Grapple->TryGrapple());
	TestFalse(TEXT("Inimigo fica"), Enemy->IsBeingPulled());
	W.Advance(150);
	TestTrue(TEXT("Puxao: liberado"), Grapple->TryGrapple());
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
	TestTrue(TEXT("Camera bloqueada"), W.PlayerController->IsLookInputIgnored());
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

	// Entrada de camera, como a do Look do Blueprint, nao chega ao PlayerController.
	W.PlayerController->RotationInput = FRotator::ZeroRotator;
	W.PlayerController->AddYawInput(10.0f);
	W.PlayerController->AddPitchInput(10.0f);
	TestTrue(TEXT("Mouse nao gira a camera"), W.PlayerController->RotationInput.IsZero());

	// Pausar e retomar nao libera.
	W.Player->TogglePause();
	W.Player->TogglePause();
	TestTrue(TEXT("Continua bloqueada depois da pausa"), W.PlayerController->IsLookInputIgnored());

	TestTrue(TEXT("Morto reinicia"), W.Player->RestartArena());
	TestFalse(TEXT("Camera liberada no reinicio"), W.PlayerController->IsLookInputIgnored());
	TestFalse(TEXT("Movimento liberado no reinicio"), W.PlayerController->IsMoveInputIgnored());
	return true;
}

#endif
