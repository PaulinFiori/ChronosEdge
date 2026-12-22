#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/ChronosLockOnComponent.h"
#include "Character/ChronosPlayerCharacter.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags LockOnTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLockOnToggleTest, "ChronosEdge.LockOn.ToggleAndSwitch", LockOnTestFlags)
bool FLockOnToggleTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	AChronosEnemyBase* Far = W.SpawnEnemy(900.0f, 0.0f);
	AChronosEnemyBase* Near = W.SpawnEnemy(600.0f, 150.0f);
	AChronosEnemyBase* Middle = W.SpawnEnemy(750.0f, -100.0f);
	W.SpawnEnemy(-300.0f, 0.0f);   // atras, fora do cone
	W.SpawnEnemy(1600.0f, -100.0f); // alem do alcance

	W.LockOn->SwitchTarget(true);
	TestFalse(TEXT("Roda sem lock-on nao trava"), W.LockOn->IsLockedOn());

	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Trava no mais proximo do cone"), W.LockOn->GetTarget() == Near);
	TestTrue(TEXT("Evento com o alvo"), W.Listener->LastTarget == Near);

	W.LockOn->ToggleLockOn();
	TestFalse(TEXT("Segundo toque solta, mesmo com outros alvos"), W.LockOn->IsLockedOn());
	TestNull(TEXT("Evento nulo"), W.Listener->LastTarget.Get());

	W.LockOn->ToggleLockOn();
	W.LockOn->SwitchTarget(true);
	TestTrue(TEXT("Sobe: do perto ao medio"), W.LockOn->GetTarget() == Middle);
	W.LockOn->SwitchTarget(true);
	TestTrue(TEXT("Sobe: do medio ao longe"), W.LockOn->GetTarget() == Far);
	W.LockOn->SwitchTarget(true);
	TestTrue(TEXT("Sobe no fim: volta ao perto"), W.LockOn->GetTarget() == Near);
	W.LockOn->SwitchTarget(false);
	TestTrue(TEXT("Desce no inicio: vai ao longe"), W.LockOn->GetTarget() == Far);
	W.LockOn->SwitchTarget(false);
	TestTrue(TEXT("Desce: do longe ao medio"), W.LockOn->GetTarget() == Middle);

	Near->Destroy();
	Far->Destroy();
	const int32 Changes = W.Listener->TargetChanges;
	W.LockOn->SwitchTarget(true);
	W.LockOn->SwitchTarget(false);
	TestTrue(TEXT("Sem outro: mantem"), W.LockOn->GetTarget() == Middle);
	TestEqual(TEXT("Sem evento"), W.Listener->TargetChanges, Changes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLockOnLossTest, "ChronosEdge.LockOn.DeathAndBreakRange", LockOnTestFlags)
bool FLockOnLossTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	AChronosEnemyBase* First = W.SpawnEnemy(600.0f, 0.0f);
	AChronosEnemyBase* Second = W.SpawnEnemy(900.0f, 100.0f);

	W.LockOn->ToggleLockOn();
	First->ApplyDamage(First->MaxHealth);
	W.Advance(20);
	TestTrue(TEXT("Morreu: pula para o proximo"), W.LockOn->GetTarget() == Second);

	Second->SetActorLocation(FVector(1700.0f, 0.0f, 0.0f));
	W.Advance(20);
	TestTrue(TEXT("1700 cm: mantem"), W.LockOn->GetTarget() == Second);

	Second->SetActorLocation(FVector(1900.0f, 0.0f, 0.0f));
	W.Advance(20);
	TestFalse(TEXT("1900 cm: solta"), W.LockOn->IsLockedOn());
	TestEqual(TEXT("Travou, trocou e soltou"), W.Listener->TargetChanges, 3);

	Second->SetActorLocation(FVector(600.0f, 0.0f, 0.0f));
	W.LockOn->ToggleLockOn();
	Second->ApplyDamage(Second->MaxHealth);
	W.Advance(20);
	TestFalse(TEXT("Ultimo alvo morreu: solta"), W.LockOn->IsLockedOn());
	TestFalse(TEXT("Olhar liberado"), W.PlayerController->IsLookInputIgnored());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLockOnRotationTest, "ChronosEdge.LockOn.RotationUnderChronos", LockOnTestFlags)
bool FLockOnRotationTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	W.SpawnEnemy(500.0f, 400.0f); // ~38.7 graus
	const bool bOrient = W.Player->GetCharacterMovement()->bOrientRotationToMovement;

	UChronosComponent* Chronos = W.Player->GetChronosComponent();
	Chronos->DrainRatePerSecond = 0.0f;
	Chronos->AddChronos(60.0f);
	TestTrue(TEXT("Chronos ativo"), Chronos->TryActivate());

	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Olhar bloqueado"), W.PlayerController->IsLookInputIgnored());
	W.Advance(20);
	const float EarlyYaw = W.PlayerController->GetControlRotation().Yaw;
	TestTrue(TEXT("Gira suave, sem estalar"), EarlyYaw > 0.0f && EarlyYaw < 30.0f);

	// 300 ms em tempo do jogador: com a escala 0.3 ainda faltariam mais de 10 graus.
	W.Advance(280);
	const float ExpectedYaw = FVector(500.0f, 400.0f, 0.0f).Rotation().Yaw;
	TestEqual(TEXT("Camera no alvo"), static_cast<float>(W.PlayerController->GetControlRotation().Yaw), ExpectedYaw, 3.0f);
	TestEqual(TEXT("Corpo no alvo"), static_cast<float>(W.Player->GetActorRotation().Yaw), ExpectedYaw, 3.0f);

	W.LockOn->Unlock();
	TestFalse(TEXT("Olhar liberado"), W.PlayerController->IsLookInputIgnored());
	TestEqual(TEXT("Orientacao restaurada"), static_cast<bool>(W.Player->GetCharacterMovement()->bOrientRotationToMovement), bOrient);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLockOnGrappleTest, "ChronosEdge.LockOn.GrappleWiderCone", LockOnTestFlags)
bool FLockOnGrappleTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	W.LockOn->RotationInterpSpeed = 0.0f;
	W.LockOn->CameraPitchOffset = 0.0f;
	W.SpawnEnemy(600.0f, 0.0f);

	UGrappleComponent* Grapple = NewObject<UGrappleComponent>(W.Player);
	Grapple->RegisterComponent();
	Grapple->bRequireLineOfSight = false;
	Grapple->bDrawDebug = false;

	// Ancora ~45 graus acima da mira.
	AActor* Anchor = W.World->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Anchor);
	Anchor->SetRootComponent(Root);
	Root->RegisterComponent();
	Anchor->SetActorLocation(FVector(700.0f, 0.0f, 700.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	W.Advance(20);

	TestNull(TEXT("Sem lock: fora do cone de 25"), Grapple->FindBestGrappleTarget());
	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Travado: cone de 60"), Grapple->FindBestGrappleTarget() == Anchor);
	TestTrue(TEXT("Gancho dispara"), Grapple->TryGrapple());
	W.Advance(20);
	TestTrue(TEXT("Lock continua"), W.LockOn->IsLockedOn());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPauseToggleTest, "ChronosEdge.UI.PauseToggle", LockOnTestFlags)
bool FPauseToggleTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;

	W.Player->TogglePause();
	TestTrue(TEXT("Pausado"), W.World->IsPaused());
	TestTrue(TEXT("Cursor visivel"), W.PlayerController->ShouldShowMouseCursor());
	TestTrue(TEXT("Evento: pausou"), W.Listener->bLastPaused);

	W.Player->TogglePause();
	TestFalse(TEXT("Retomado"), W.World->IsPaused());
	TestFalse(TEXT("Cursor escondido"), W.PlayerController->ShouldShowMouseCursor());
	TestFalse(TEXT("Evento: retomou"), W.Listener->bLastPaused);
	TestEqual(TEXT("Dois eventos"), W.Listener->PauseChanges, 2);
	return true;
}

#endif
