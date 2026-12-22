#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraModifier_CameraShake.h"
#include "Camera/PlayerCameraManager.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Enemies/ChronosEnemyDrone.h"
#include "Feedback/ChronosFeedbackComponent.h"
#include "Tests/ChronosTestWorld.h"
#include "UI/ChronosHUDWidget.h"

namespace
{
	constexpr EAutomationTestFlags FeedbackTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	int32 CountShakes(const APlayerController& PlayerController)
	{
		UCameraModifier_CameraShake* Modifier = Cast<UCameraModifier_CameraShake>(
			PlayerController.PlayerCameraManager->FindCameraModifierByClass(UCameraModifier_CameraShake::StaticClass()));
		TArray<FActiveCameraShakeInfo> Shakes;
		if (Modifier)
		{
			Modifier->GetActiveCameraShakes(Shakes);
		}
		// Os vagos ficam na lista como nulos.
		return Shakes.FilterByPredicate([](const FActiveCameraShakeInfo& Info) { return Info.ShakeInstance != nullptr; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeavyAttackCostTest, "ChronosEdge.Combat.HeavyAttackCost", FeedbackTestFlags)
bool FHeavyAttackCostTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	AChronosEnemyBase* Enemy = W.SpawnEnemy(150.0f, 0.0f);

	TestTrue(TEXT("Conecta"), Combat->HeavyAttack());
	TestEqual(TEXT("Gasta 30"), Combat->GetStamina(), 70.0f);
	TestEqual(TEXT("40 de dano"), Enemy->GetHealth(), 80.0f);
	TestEqual(TEXT("35 de postura"), Enemy->GetPosture(), 65.0f);
	TestTrue(TEXT("Evento"), Combat->GetLastEvent() == EChronosCombatEvent::HeavyHit);
	TestFalse(TEXT("Swing bloqueia o leve"), Combat->LightAttack());
	TestFalse(TEXT("Swing bloqueia o pesado"), Combat->HeavyAttack());
	TestEqual(TEXT("Recusado nao gasta"), Combat->GetStamina(), 70.0f);

	TestTrue(TEXT("Gasta o resto"), Combat->TrySpendStamina(50.0f));
	W.Advance(500);
	const float Stamina = Combat->GetStamina();
	TestFalse(TEXT("Sem stamina nao sai"), Combat->HeavyAttack());
	TestEqual(TEXT("Nada gasto"), Combat->GetStamina(), Stamina);
	TestEqual(TEXT("Nenhum dano"), Enemy->GetHealth(), 80.0f);
	TestTrue(TEXT("Sem stamina nao trava o leve"), Combat->LightAttack());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeavyAttackStaggerTest, "ChronosEdge.Combat.HeavyAttackStagger", FeedbackTestFlags)
bool FHeavyAttackStaggerTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();

	AChronosEnemyBase* Breaking = W.SpawnEnemy(150.0f, 0.0f);
	Breaking->ApplyPostureDamage(70.0f);
	Combat->ApplyHeavyHit(Breaking);
	TestTrue(TEXT("Quebra a postura"), Breaking->IsStaggered());
	TestTrue(TEXT("Evento de quebra"), Combat->GetLastEvent() == EChronosCombatEvent::PostureBreak);
	TestEqual(TEXT("O golpe que quebra nao leva bonus"), Breaking->GetHealth(), 80.0f);

	Combat->ApplyHeavyHit(Breaking);
	TestTrue(TEXT("Evento de finalizador"), Combat->GetLastEvent() == EChronosCombatEvent::Finisher);
	TestTrue(TEXT("Morto com 2x"), Breaking->IsDead());
	TestEqual(TEXT("+10 Chronos"), W.Player->GetChronosComponent()->GetChronos(), 10.0f);

	AChronosEnemyBase* Staggered = W.SpawnEnemy(150.0f, 100.0f);
	Staggered->ApplyPostureDamage(100.0f);
	Combat->ApplyHeavyHit(Staggered);
	TestEqual(TEXT("80 de dano em Stagger"), Staggered->GetHealth(), 40.0f);

	// O pesado interrompe a cadeia do leve.
	AChronosEnemyBase* Chain = W.SpawnEnemy(150.0f, 200.0f);
	Combat->ApplyLightHit(Chain);
	W.Advance(230);
	Combat->ApplyHeavyHit(Chain);
	Combat->ApplyLightHit(Chain);
	TestEqual(TEXT("Leve depois do pesado sem combo"), Chain->GetHealth(), 50.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeavyAttackTextTest, "ChronosEdge.UI.HeavyAttackText", FeedbackTestFlags)
bool FHeavyAttackTextTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	AChronosEnemyBase* Enemy = W.SpawnEnemy(150.0f, 0.0f);
	Enemy->MaxHealth = 1000.0f;
	UChronosHUDWidget* HUD = CreateWidget<UChronosHUDWidget>(W.World);
	HUD->CombatFeedbackText = NewObject<UTextBlock>(HUD);
	HUD->BindToPlayer(Combat, W.Player->GetChronosComponent(), nullptr);

	auto Text = [HUD]()
	{
		HUD->RefreshValues();
		return HUD->CombatFeedbackText->GetText().ToString();
	};

	Combat->ApplyHeavyHit(Enemy);
	TestEqual(TEXT("Pesado"), Text(), FString(TEXT("GOLPE PESADO!")));
	Enemy->ApplyPostureDamage(30.0f);
	Combat->ApplyHeavyHit(Enemy);
	TestEqual(TEXT("Quebra, sem repetir STAGGER"), Text(), FString(TEXT("POSTURA QUEBRADA!")));
	Combat->ApplyHeavyHit(Enemy);
	TestEqual(TEXT("Finalizador"), Text(), FString(TEXT("FINALIZADOR!\nSTAGGER")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFeedbackNullHooksTest, "ChronosEdge.Feedback.NullHooks", FeedbackTestFlags)
bool FFeedbackNullHooksTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosFeedbackComponent* Feedback = W.Player->GetFeedbackComponent();
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	UChronosComponent* Chronos = W.Player->GetChronosComponent();
	AChronosEnemyBase* Enemy = W.SpawnEnemy(150.0f, 0.0f);

	// Todos os momentos sem nenhum asset, com e sem o Chronos.
	auto PlayAll = [Feedback]()
	{
		for (int32 Cue = 0; Cue <= static_cast<int32>(EChronosFeedbackCue::Dodge); ++Cue)
		{
			Feedback->PlayCue(static_cast<EChronosFeedbackCue>(Cue), FVector::ZeroVector);
		}
	};
	PlayAll();
	Chronos->AddChronos(60.0f);
	TestTrue(TEXT("Liga"), Chronos->TryActivate());
	PlayAll();
	Chronos->DeactivateChronos();
	TestEqual(TEXT("Chronos ligado ouvido"), Feedback->GetCueCount(EChronosFeedbackCue::ChronosOn), 3);

	// O combate chega ao componente.
	Combat->ApplyLightHit(Enemy);
	TestEqual(TEXT("Leve"), Feedback->GetCueCount(EChronosFeedbackCue::LightHit), 3);
	Combat->StartParry();
	Combat->ReceiveHit(20.0f, Enemy);
	TestEqual(TEXT("Parry"), Feedback->GetCueCount(EChronosFeedbackCue::PerfectParry), 3);
	TestEqual(TEXT("Stagger"), Feedback->GetCueCount(EChronosFeedbackCue::Stagger), 3);
	W.Advance(500);
	Combat->ReceiveHit(5.0f, nullptr);
	TestEqual(TEXT("Dano"), Feedback->GetCueCount(EChronosFeedbackCue::Damaged), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFeedbackDodgeTest, "ChronosEdge.Feedback.DodgeCue", FeedbackTestFlags)
bool FFeedbackDodgeTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosFeedbackComponent* Feedback = W.Player->GetFeedbackComponent();
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	Feedback->DodgeSound = nullptr;

	TestTrue(TEXT("Esquiva sem som configurado"), Combat->Dodge());
	TestEqual(TEXT("Momento da esquiva"), Feedback->GetCueCount(EChronosFeedbackCue::Dodge), 1);
	TestEqual(TEXT("Nao e Esquiva Perfeita"), Feedback->GetCueCount(EChronosFeedbackCue::PerfectDodge), 0);

	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	TestTrue(TEXT("Dash aereo"), Combat->Dodge());
	TestEqual(TEXT("Dash aereo tambem toca"), Feedback->GetCueCount(EChronosFeedbackCue::Dodge), 2);
	TestFalse(TEXT("Segundo dash no mesmo salto"), Combat->Dodge());

	W.Player->GetCharacterMovement()->DisableMovement();
	TestTrue(TEXT("Gasta a stamina"), Combat->TrySpendStamina(Combat->GetStamina()));
	TestFalse(TEXT("Sem stamina"), Combat->Dodge());
	TestEqual(TEXT("Recusada nao toca"), Feedback->GetCueCount(EChronosFeedbackCue::Dodge), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFeedbackShakeTest, "ChronosEdge.Feedback.CameraShake", FeedbackTestFlags)
bool FFeedbackShakeTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosFeedbackComponent* Feedback = W.Player->GetFeedbackComponent();
	AChronosEnemyBase* Enemy = W.SpawnEnemy(400.0f, 0.0f);
	APlayerCameraManager* Camera = W.PlayerController->PlayerCameraManager;
	if (!TestNotNull(TEXT("Camera"), Camera))
	{
		return false;
	}
	// Sem LocalPlayer a camera do mundo de teste nao atualizaria.
	Camera->bUseClientSideCameraUpdates = false;

	W.Advance(50);
	const FRotator Still = Camera->GetCameraRotation();
	Feedback->PlayCue(EChronosFeedbackCue::Damaged, FVector::ZeroVector);
	W.Advance(20);
	TestFalse(TEXT("Mexe na camera"), Camera->GetCameraRotation().Equals(Still, 0.05f));
	W.Advance(300);
	TestTrue(TEXT("Volta ao lugar"), Camera->GetCameraRotation().Equals(Still, 0.05f));
	W.LockOn->ToggleLockOn();

	Feedback->LightHitShake.Scale = 0.0f;
	Feedback->PlayCue(EChronosFeedbackCue::LightHit, FVector::ZeroVector);
	TestEqual(TEXT("Escala 0 nao treme"), CountShakes(*W.PlayerController), 0);

	Feedback->PlayCue(EChronosFeedbackCue::Damaged, FVector::ZeroVector);
	TestEqual(TEXT("Tremor procedural"), CountShakes(*W.PlayerController), 1);
	W.Advance(100);
	TestTrue(TEXT("Lock-on mantido"), W.LockOn->GetTarget() == Enemy);
	W.Advance(200);
	TestEqual(TEXT("Acaba sozinho"), CountShakes(*W.PlayerController), 0);

	W.Player->TogglePause();
	Feedback->PlayCue(EChronosFeedbackCue::Damaged, FVector::ZeroVector);
	TestEqual(TEXT("Pausado: sem tremor"), CountShakes(*W.PlayerController), 0);
	TestEqual(TEXT("Pausado: nao conta"), Feedback->GetCueCount(EChronosFeedbackCue::Damaged), 2);
	W.Player->TogglePause();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFeedbackGrappleTest, "ChronosEdge.Feedback.GrappleHook", FeedbackTestFlags)
bool FFeedbackGrappleTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;

	// Como no Blueprint filho: o gancho ja existe quando o BeginPlay liga os ouvintes.
	AChronosPlayerCharacter* Player = W.World->SpawnActorDeferred<AChronosPlayerCharacter>(
		AChronosPlayerCharacter::StaticClass(), FTransform(FVector(0.0f, 1000.0f, 0.0f)), nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	UGrappleComponent* Grapple = NewObject<UGrappleComponent>(Player);
	Grapple->RegisterComponent();
	Player->FinishSpawning(FTransform(FVector(0.0f, 1000.0f, 0.0f)));

	Grapple->OnGrappleFired.Broadcast();
	TestEqual(TEXT("Gancho ouvido"), Player->GetFeedbackComponent()->GetCueCount(EChronosFeedbackCue::Grapple), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHitFlashTimerTest, "ChronosEdge.Feedback.HitFlashAmount", FeedbackTestFlags)
bool FHitFlashTimerTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	AChronosEnemyDrone* Drone = W.World->SpawnActor<AChronosEnemyDrone>(FVector(150.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Drone->bAutoAttack = false;
	UStaticMeshComponent* Body = Drone->FindComponentByClass<UStaticMeshComponent>();

	TestEqual(TEXT("Comeca apagado"), Drone->GetHitFlashAmount(), 0.0f);
	Drone->ApplyDamage(10.0f);
	TestEqual(TEXT("Cheio no golpe"), Drone->GetHitFlashAmount(), 1.0f);
	TestNotNull(TEXT("Overlay no corpo"), Body->GetOverlayMaterial());
	W.Advance(90);
	TestTrue(TEXT("Apagando"), Drone->GetHitFlashAmount() > 0.0f && Drone->GetHitFlashAmount() < 1.0f);

	// Um novo golpe reinicia o timer.
	Drone->ApplyDamage(10.0f);
	TestEqual(TEXT("Reiniciado"), Drone->GetHitFlashAmount(), 1.0f);
	W.Advance(130);
	TestEqual(TEXT("Zerado"), Drone->GetHitFlashAmount(), 0.0f);
	TestNull(TEXT("Overlay removido"), Body->GetOverlayMaterial());

	// Morre no meio do flash: o ator continua caindo, mas nao pode ficar branco.
	Drone->ApplyDamage(10.0f);
	W.Advance(30);
	TestTrue(TEXT("Golpe fatal"), Drone->ApplyDamage(1000.0f));
	TestEqual(TEXT("Morto apagado"), Drone->GetHitFlashAmount(), 0.0f);
	TestNull(TEXT("Morto sem overlay"), Body->GetOverlayMaterial());
	return true;
}

#endif
