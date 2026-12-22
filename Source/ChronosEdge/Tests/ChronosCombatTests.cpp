#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/ChronosPlayerCharacter.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosCombatFeedbackSubsystem.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "UI/ChronosDebugHUD.h"

namespace
{
	constexpr EAutomationTestFlags CombatTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Mundo com BeginPlay e tick de verdade: jogador na origem e um inimigo a frente. */
	struct FCombatWorld
	{
		UWorld* World = nullptr;
		AChronosPlayerCharacter* Player = nullptr;
		AChronosEnemyBase* Enemy = nullptr;
		UChronosCombatComponent* Combat = nullptr;
		UChronosComponent* Chronos = nullptr;

		FCombatWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->GetWorldSettings()->NotifyBeginPlay();

			Player = World->SpawnActor<AChronosPlayerCharacter>();
			Enemy = World->SpawnActor<AChronosEnemyBase>(FVector(150.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
			// Sem chao no mundo de teste: trava os personagens no lugar.
			Player->GetCharacterMovement()->DisableMovement();
			Enemy->GetCharacterMovement()->DisableMovement();
			Enemy->bAutoAttack = false;

			Combat = Player->GetCombatComponent();
			Chronos = Player->GetChronosComponent();
		}

		~FCombatWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** Avanca o mundo em passos de 1 ms. */
		void Advance(int32 Milliseconds)
		{
			for (int32 Step = 0; Step < Milliseconds; ++Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, 0.001f);
			}
		}

		void ActivateChronos()
		{
			Chronos->DrainRatePerSecond = 0.0f;
			Chronos->AddChronos(60.0f);
			Chronos->TryActivate();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatParryTest, "ChronosEdge.Combat.ParryWindow", CombatTestFlags)
bool FCombatParryTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	W.Combat->StartParry();
	W.Advance(100);
	TestTrue(TEXT("100 ms: parry"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Parried);
	TestEqual(TEXT("Dano 0"), W.Combat->GetHealth(), 100.0f);
	TestEqual(TEXT("+25 Chronos"), W.Chronos->GetChronos(), 25.0f);
	TestTrue(TEXT("Parry quebra a postura"), W.Enemy->IsStaggered());

	W.Combat->StartParry();
	W.Advance(150);
	TestTrue(TEXT("150 ms: falha"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Damaged);
	TestEqual(TEXT("Toma dano"), W.Combat->GetHealth(), 80.0f);
	TestEqual(TEXT("+0 Chronos"), W.Chronos->GetChronos(), 25.0f);

	W.Advance(350);
	W.Combat->bUseWindowAssist = true;
	W.Combat->StartParry();
	W.Advance(190);
	TestTrue(TEXT("190 ms com assistencia"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Parried);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatParrySpamTest, "ChronosEdge.Combat.ParrySpam", CombatTestFlags)
bool FCombatParrySpamTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	TestTrue(TEXT("Primeiro aperto abre a janela"), W.Combat->StartParry());
	W.Advance(200);
	TestFalse(TEXT("Em recuperacao aos 200 ms"), W.Combat->StartParry());
	TestTrue(TEXT("Spam nao reabre a janela"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Damaged);
	W.Advance(240);
	TestFalse(TEXT("Ainda em recuperacao aos 440 ms"), W.Combat->StartParry());
	W.Advance(20);
	TestTrue(TEXT("Livre aos 460 ms"), W.Combat->StartParry());

	W.Advance(100);
	TestTrue(TEXT("Parry perfeito"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Parried);
	TestTrue(TEXT("Perfeito zera a recuperacao"), W.Combat->StartParry());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatAttackSpamTest, "ChronosEdge.Combat.LightAttackSpam", CombatTestFlags)
bool FCombatAttackSpamTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	TestTrue(TEXT("Primeiro golpe"), W.Combat->LightAttack());
	TestFalse(TEXT("Mesmo instante: ignorado"), W.Combat->LightAttack());
	W.Advance(200);
	TestFalse(TEXT("200 ms: ignorado"), W.Combat->LightAttack());
	TestEqual(TEXT("Um golpe so de dano"), W.Enemy->GetHealth(), 105.0f);
	W.Advance(30);
	TestTrue(TEXT("230 ms: sai"), W.Combat->LightAttack());
	TestEqual(TEXT("Com combo"), W.Enemy->GetHealth(), 87.75f);

	// Clique no fim da janela ampliada ainda encadeia.
	W.Advance(500);
	W.Combat->LightAttack();
	TestEqual(TEXT("500 ms: combo"), W.Enemy->GetHealth(), 70.5f);
	TestEqual(TEXT("+4 por golpe encadeado"), W.Chronos->GetChronos(), 8.0f);

	// Golpe no vazio tambem ocupa o swing.
	W.Advance(230);
	W.Enemy->SetActorLocation(FVector(400.0f, 0.0f, 0.0f));
	TestFalse(TEXT("No vazio"), W.Combat->LightAttack());
	W.Enemy->SetActorLocation(FVector(150.0f, 0.0f, 0.0f));
	TestFalse(TEXT("Cooldown do golpe no vazio"), W.Combat->LightAttack());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatDodgeTest, "ChronosEdge.Combat.DodgeWindow", CombatTestFlags)
bool FCombatDodgeTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	TestTrue(TEXT("Esquiva"), W.Combat->Dodge());
	W.Advance(120);
	TestTrue(TEXT("120 ms: perfeita"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::PerfectDodged);
	TestEqual(TEXT("Dano 0"), W.Combat->GetHealth(), 100.0f);
	TestEqual(TEXT("+15 Chronos"), W.Chronos->GetChronos(), 15.0f);

	W.Combat->Dodge();
	W.Advance(200);
	TestTrue(TEXT("200 ms: falha"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Damaged);
	TestEqual(TEXT("Toma dano"), W.Combat->GetHealth(), 80.0f);
	TestEqual(TEXT("+0 Chronos"), W.Chronos->GetChronos(), 15.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatComboTest, "ChronosEdge.Combat.ComboWindow", CombatTestFlags)
bool FCombatComboTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Primeiro golpe: dano base"), W.Enemy->GetHealth(), 105.0f);
	TestEqual(TEXT("Primeiro golpe: sem Chronos"), W.Chronos->GetChronos(), 0.0f);

	W.Advance(250);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("250 ms: +15% de dano"), W.Enemy->GetHealth(), 87.75f);
	TestEqual(TEXT("+4 Chronos"), W.Chronos->GetChronos(), 4.0f);

	// A janela de 300 ms conta a partir do fim do cooldown: fecha aos 520 ms.
	W.Advance(550);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("550 ms: dano base"), W.Enemy->GetHealth(), 72.75f);
	TestEqual(TEXT("Sem bonus de Chronos"), W.Chronos->GetChronos(), 4.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatStaminaTest, "ChronosEdge.Combat.Stamina", CombatTestFlags)
bool FCombatStaminaTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	W.Combat->LightAttack();
	TestEqual(TEXT("Golpe leve nao gasta"), W.Combat->GetStamina(), 100.0f);

	W.Combat->Dodge();
	TestEqual(TEXT("Esquiva gasta 20"), W.Combat->GetStamina(), 80.0f);
	W.Advance(600);
	TestNearlyEqual(TEXT("Parada por 0.6 s"), W.Combat->GetStamina(), 80.0f, 0.05f);
	W.Advance(500);
	TestNearlyEqual(TEXT("28/s"), W.Combat->GetStamina(), 94.0f, 0.05f);
	W.Advance(500);
	TestEqual(TEXT("Limitada a 100"), W.Combat->GetStamina(), 100.0f);

	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	W.Player->GetCharacterMovement()->GravityScale = 0.0f;
	TestTrue(TEXT("Dash aereo"), W.Combat->Dodge());
	TestEqual(TEXT("Dash gasta 25"), W.Combat->GetStamina(), 75.0f);
	TestFalse(TEXT("1 dash por salto"), W.Combat->Dodge());
	W.Combat->ResetAirDash();
	TestTrue(TEXT("Gancho reseta o dash"), W.Combat->Dodge());
	W.Player->Landed(FHitResult());
	TestTrue(TEXT("Pousar reseta o dash"), W.Combat->Dodge());

	// Restam 25: um ultimo dash zera, o seguinte e recusado.
	W.Combat->ResetAirDash();
	TestTrue(TEXT("Ultimo dash"), W.Combat->Dodge());
	W.Combat->ResetAirDash();
	TestFalse(TEXT("Sem stamina nao executa"), W.Combat->Dodge());
	TestEqual(TEXT("Stamina nao fica negativa"), W.Combat->GetStamina(), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatChronosLockTest, "ChronosEdge.Combat.ChronosGainLock", CombatTestFlags)
bool FCombatChronosLockTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;
	W.ActivateChronos();

	W.Combat->ApplyLightHit(W.Enemy);
	W.Advance(100);
	W.Combat->ApplyLightHit(W.Enemy);

	W.Combat->StartParry();
	W.Advance(100);
	TestTrue(TEXT("Parry funciona"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::Parried);

	W.Combat->Dodge();
	W.Advance(120);
	TestTrue(TEXT("Esquiva funciona"), W.Combat->ReceiveHit(20.0f, W.Enemy) == EChronosHitResult::PerfectDodged);

	W.Enemy->ApplyDamage(W.Enemy->GetHealth() - 1.0f);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Nenhum ganho com o Chronos ligado"), W.Chronos->GetChronos(), 60.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatExecutionTest, "ChronosEdge.Combat.LightAttackAndExecution", CombatTestFlags)
bool FCombatExecutionTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	W.Enemy->SetActorLocation(FVector(400.0f, 0.0f, 0.0f));
	TestFalse(TEXT("Fora de alcance"), W.Combat->LightAttack());
	W.Advance(230);
	W.Enemy->SetActorLocation(FVector(-150.0f, 0.0f, 0.0f));
	TestFalse(TEXT("Atras do jogador"), W.Combat->LightAttack());
	W.Advance(230);
	W.Enemy->SetActorLocation(FVector(150.0f, 0.0f, 0.0f));
	TestTrue(TEXT("A frente conecta"), W.Combat->LightAttack());
	TestEqual(TEXT("Dano aplicado"), W.Enemy->GetHealth(), 105.0f);

	W.Advance(550);
	W.Enemy->ApplyDamage(100.0f);
	W.Combat->LightAttack();
	TestTrue(TEXT("HP zerado"), W.Enemy->IsDead());
	TestTrue(TEXT("Inimigo removido"), W.Enemy->IsActorBeingDestroyed());
	TestEqual(TEXT("+10 Chronos"), W.Chronos->GetChronos(), 10.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatStaggerTest, "ChronosEdge.Combat.PostureAndScaledStagger", CombatTestFlags)
bool FCombatStaggerTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	TestFalse(TEXT("85 de postura nao atordoa"), W.Enemy->ApplyPostureDamage(85.0f));
	TestTrue(TEXT("Zerar atordoa"), W.Enemy->ApplyPostureDamage(15.0f));
	TestFalse(TEXT("Atordoado nao ataca"), W.Enemy->StartTestAttack(W.Player));
	W.Advance(1990);
	TestTrue(TEXT("Ainda atordoado em 1.99 s"), W.Enemy->IsStaggered());
	W.Advance(20);
	TestFalse(TEXT("Sai em 2 s"), W.Enemy->IsStaggered());
	TestEqual(TEXT("Postura restaurada"), W.Enemy->GetPosture(), 100.0f);

	W.ActivateChronos();
	W.Enemy->ApplyPostureDamage(100.0f);
	W.Advance(6600);
	TestTrue(TEXT("Chronos: ainda atordoado em 6.6 s"), W.Enemy->IsStaggered());
	W.Advance(100);
	TestFalse(TEXT("Chronos: sai em ~6.67 s"), W.Enemy->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatTelegraphTest, "ChronosEdge.Combat.TelegraphedAttack", CombatTestFlags)
bool FCombatTelegraphTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;

	TestTrue(TEXT("Inicia telegrafia"), W.Enemy->StartTestAttack(W.Player));
	W.Advance(590);
	TestEqual(TEXT("Sem dano antes do fim"), W.Combat->GetHealth(), 100.0f);
	W.Advance(20);
	TestEqual(TEXT("Golpe aos 0.6 s"), W.Combat->GetHealth(), 80.0f);

	// Com Chronos a telegrafia dura 2 s reais, mas a janela de parry continua em 133 ms.
	W.ActivateChronos();
	W.Advance(7000);
	W.Enemy->StartTestAttack(W.Player);
	W.Advance(1900);
	TestEqual(TEXT("Telegrafia dilatada"), W.Combat->GetHealth(), 80.0f);
	W.Combat->StartParry();
	W.Advance(150);
	TestEqual(TEXT("Parry no tempo certo anula"), W.Combat->GetHealth(), 80.0f);
	TestTrue(TEXT("Atacante atordoado"), W.Enemy->IsStaggered());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeedbackTest, "ChronosEdge.Combat.FloatingTextAndHitFlash", CombatTestFlags)
bool FCombatFeedbackTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;
	UChronosCombatFeedbackSubsystem* Feedback = W.World->GetSubsystem<UChronosCombatFeedbackSubsystem>();

	auto Has = [Feedback](EChronosFloatingText Kind, const TCHAR* Text)
	{
		return Feedback->GetActiveTexts().ContainsByPredicate(
			[=](const FChronosFloatingText& Item) { return Item.Kind == Kind && Item.Text == Text; });
	};

	W.Combat->ApplyLightHit(W.Enemy);
	TestTrue(TEXT("Dano"), Has(EChronosFloatingText::Damage, TEXT("-15")));
	TestTrue(TEXT("Postura"), Has(EChronosFloatingText::Posture, TEXT("-15")));
	TestTrue(TEXT("Flash ligado"), W.Enemy->IsHitFlashing());
	W.Advance(110);
	TestTrue(TEXT("Flash aos 110 ms"), W.Enemy->IsHitFlashing());
	W.Advance(20);
	TestFalse(TEXT("Flash apagado aos 120 ms"), W.Enemy->IsHitFlashing());

	W.Combat->ApplyLightHit(W.Enemy);
	TestTrue(TEXT("Combo"), Has(EChronosFloatingText::Combo, TEXT("COMBO!")));

	W.Combat->StartParry();
	W.Combat->ReceiveHit(20.0f, W.Enemy);
	TestTrue(TEXT("Parry"), Has(EChronosFloatingText::Parry, TEXT("PARRY!")));
	TestTrue(TEXT("Stagger"), Has(EChronosFloatingText::Stagger, TEXT("STAGGER")));

	W.Advance(610);
	TestEqual(TEXT("Textos somem em 0.6 s"), Feedback->GetActiveTexts().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHitstopTest, "ChronosEdge.Combat.Hitstop", CombatTestFlags)
bool FCombatHitstopTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;
	constexpr float Frozen = AChronosEnemyBase::HitstopTimeDilation;

	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Jogador congelado"), W.Player->CustomTimeDilation, Frozen);
	TestEqual(TEXT("Inimigo congelado"), W.Enemy->CustomTimeDilation, Frozen);
	W.Advance(45);
	TestEqual(TEXT("Jogador volta"), W.Player->CustomTimeDilation, 1.0f);
	TestEqual(TEXT("Inimigo volta"), W.Enemy->CustomTimeDilation, 1.0f);

	W.ActivateChronos();
	W.Combat->StartParry();
	W.Combat->ReceiveHit(20.0f, W.Enemy);
	W.Advance(70);
	TestEqual(TEXT("Parry ainda congela aos 70 ms"), W.Enemy->CustomTimeDilation, Frozen);
	W.Advance(20);
	TestEqual(TEXT("Jogador volta a 1.0"), W.Player->CustomTimeDilation, 1.0f);
	TestEqual(TEXT("Inimigo volta ao fator do Chronos"), W.Enemy->CustomTimeDilation, 0.3f);

	W.Combat->HitstopDuration = 0.0f;
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("0 desliga"), W.Player->CustomTimeDilation, 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatBarOcclusionTest, "ChronosEdge.Combat.EnemyBarOcclusion", CombatTestFlags)
bool FCombatBarOcclusionTest::RunTest(const FString& Parameters)
{
	FCombatWorld W;
	const FVector Anchor(150.0f, 0.0f, 150.0f);
	const FVector HighCamera(-300.0f, 0.0f, 500.0f);
	auto Blocked = [&](const FVector& Camera)
	{
		return AChronosDebugHUD::IsViewBlocked(*W.World, Camera, Anchor, W.Enemy, W.Player);
	};

	TestFalse(TEXT("Camera alta: livre"), Blocked(HighCamera));
	TestTrue(TEXT("Jogador na frente"), Blocked(FVector(-300.0f, 0.0f, -150.0f)));

	// Parede entre a camera alta e a barra.
	AActor* Wall = W.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
	Box->SetBoxExtent(FVector(10.0f, 200.0f, 200.0f));
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Wall->SetRootComponent(Box);
	Box->RegisterComponent();
	Wall->SetActorLocation(FVector(-100.0f, 0.0f, 300.0f));
	TestTrue(TEXT("Parede na frente"), Blocked(HighCamera));
	return true;
}

#endif
