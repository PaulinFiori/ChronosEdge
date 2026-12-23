#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Tests/ChronosTestWorld.h"
#include "Components/WidgetComponent.h"
#include "UI/ChronosDeathScreenWidget.h"
#include "UI/ChronosEnemyOverheadWidget.h"
#include "UI/ChronosHUDWidget.h"
#include "UI/ChronosPauseMenuWidget.h"

namespace
{
	constexpr EAutomationTestFlags UITestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDWidgetTest, "ChronosEdge.UI.HUDWidget", UITestFlags)
bool FHUDWidgetTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UGrappleComponent* Grapple = NewObject<UGrappleComponent>(W.Player);
	Grapple->RegisterComponent();
	Grapple->bDrawDebug = false;
	AActor* Anchor = W.World->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Anchor);
	Anchor->SetRootComponent(Root);
	Root->RegisterComponent();
	Anchor->SetActorLocation(FVector(800.0f, 0.0f, 200.0f));
	Anchor->Tags.Add(TEXT("GrapplePoint"));
	W.Advance(20);

	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	UChronosComponent* Chronos = W.Player->GetChronosComponent();
	UChronosHUDWidget* HUD = CreateWidget<UChronosHUDWidget>(W.World);
	// Sem Widget Blueprint, os BindWidget sao preenchidos a mao.
	HUD->HealthBar = NewObject<UProgressBar>(HUD);
	HUD->ChronosStateText = NewObject<UTextBlock>(HUD);
	HUD->GrappleText = NewObject<UTextBlock>(HUD);
	HUD->BindToPlayer(Combat, Chronos, Grapple);

	TestEqual(TEXT("HP cheio"), HUD->HealthPercent, 1.0f);
	TestEqual(TEXT("Chronos vazio"), HUD->ChronosPercent, 0.0f);
	TestEqual(TEXT("Gancho pronto"), HUD->GrappleText->GetText().ToString(), FString(TEXT("GANCHO: PRONTO")));

	Combat->ReceiveHit(25.0f, nullptr);
	Combat->TrySpendStamina(40.0f);
	Chronos->DrainRatePerSecond = 0.0f;
	Chronos->AddChronos(60.0f);
	HUD->RefreshValues();
	TestEqual(TEXT("HP 75%"), HUD->HealthPercent, 0.75f);
	TestEqual(TEXT("Barra de HP"), HUD->HealthBar->GetPercent(), 0.75f);
	TestEqual(TEXT("Stamina 60%"), HUD->StaminaPercent, 0.6f);
	TestEqual(TEXT("Chronos 60%"), HUD->ChronosPercent, 0.6f);
	TestTrue(TEXT("Chronos pronto"), HUD->bChronosReady);
	TestTrue(TEXT("Chronos liga"), Chronos->TryActivate());
	HUD->RefreshValues();
	TestEqual(TEXT("Estado ativo"), HUD->ChronosStateText->GetText().ToString(), FString(TEXT("ATIVO")));

	// Os eventos do gancho atualizam o texto sem precisar de Tick do widget.
	TestTrue(TEXT("Gancho dispara"), Grapple->TryGrapple());
	TestEqual(TEXT("Recarga no inicio"), HUD->GrappleText->GetText().ToString(), FString(TEXT("GANCHO: 2.0s")));
	W.Advance(2100);
	TestEqual(TEXT("Recarga no fim"), HUD->GrappleText->GetText().ToString(), FString(TEXT("GANCHO: PRONTO")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMenuWidgetsTest, "ChronosEdge.UI.PauseAndDeathWidgets", UITestFlags)
bool FMenuWidgetsTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosPauseMenuWidget* Pause = CreateWidget<UChronosPauseMenuWidget>(W.World);
	UChronosDeathScreenWidget* Death = CreateWidget<UChronosDeathScreenWidget>(W.World);
	Pause->BindToPlayer(W.Player);
	Death->BindToPlayer(W.Player);

	TestTrue(TEXT("Pausa escondida"), Pause->GetVisibility() == ESlateVisibility::Collapsed);
	TestTrue(TEXT("Morte escondida"), Death->GetVisibility() == ESlateVisibility::Collapsed);

	W.Player->TogglePause();
	TestTrue(TEXT("Pausa aparece"), Pause->GetVisibility() == ESlateVisibility::Visible);
	Pause->ResumeGame();
	TestFalse(TEXT("Retomou"), W.World->IsPaused());
	TestTrue(TEXT("Pausa some"), Pause->GetVisibility() == ESlateVisibility::Collapsed);
	Pause->ResumeGame();
	TestFalse(TEXT("Retomar de novo nao pausa"), W.World->IsPaused());

	W.Player->GetCombatComponent()->ReceiveHit(1000.0f, nullptr);
	TestTrue(TEXT("Morte aparece"), Death->GetVisibility() == ESlateVisibility::Visible);
	W.Player->TogglePause();
	TestTrue(TEXT("Morte some na pausa"), Death->GetVisibility() == ESlateVisibility::Collapsed);
	W.Player->TogglePause();
	TestTrue(TEXT("Morte volta"), Death->GetVisibility() == ESlateVisibility::Visible);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyOverheadWidgetTest, "ChronosEdge.UI.EnemyOverheadWidget", UITestFlags)
bool FEnemyOverheadWidgetTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	AChronosEnemyBase* Enemy = W.SpawnEnemy(400.0f, 0.0f);
	AChronosEnemyBase* Other = W.SpawnEnemy(600.0f, 150.0f);
	TestTrue(TEXT("Componente em Screen space"), Enemy->GetOverheadComponent()->GetWidgetSpace() == EWidgetSpace::Screen);
	TestNotNull(TEXT("Classe do WBP atribuida"), Enemy->GetOverheadComponent()->GetWidgetClass().Get());

	UChronosEnemyOverheadWidget* Widget = CreateWidget<UChronosEnemyOverheadWidget>(W.World);
	Widget->HealthBar = NewObject<UProgressBar>(Widget);
	Widget->PostureBar = NewObject<UProgressBar>(Widget);
	Widget->StatusText = NewObject<UTextBlock>(Widget);
	Widget->LockOnMarker = NewObject<UTextBlock>(Widget);
	Widget->BindToEnemy(Enemy, W.LockOn);

	TestEqual(TEXT("HP cheio"), Widget->HealthBar->GetPercent(), 1.0f);
	TestEqual(TEXT("Nome"), Widget->StatusText->GetText().ToString(), FString(TEXT("Espadachim")));
	TestTrue(TEXT("Sem marcador"), Widget->LockOnMarker->GetVisibility() == ESlateVisibility::Hidden);

	Enemy->ApplyDamage(30.0f);
	Enemy->ApplyPostureDamage(40.0f);
	Widget->RefreshValues();
	TestEqual(TEXT("HP 75%"), Widget->HealthBar->GetPercent(), 0.75f);
	TestEqual(TEXT("Postura 60%"), Widget->PostureBar->GetPercent(), 0.6f);

	TestTrue(TEXT("Telegrafia"), Enemy->StartTestAttack(W.Player));
	Widget->RefreshValues();
	TestEqual(TEXT("Aviso de ataque"), Widget->StatusText->GetText().ToString(), FString(TEXT("ATAQUE!")));
	Enemy->ApplyPostureDamage(100.0f);
	Widget->RefreshValues();
	TestEqual(TEXT("Stagger"), Widget->StatusText->GetText().ToString(), FString(TEXT("STAGGER")));

	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Marcador no alvo"), Widget->LockOnMarker->GetVisibility() == ESlateVisibility::HitTestInvisible);
	W.LockOn->SwitchTarget(true);
	TestTrue(TEXT("Marcador sai ao trocar"), Widget->LockOnMarker->GetVisibility() == ESlateVisibility::Hidden);

	// Camera de terceira pessoa: atras e acima do jogador.
	const FVector Camera(-300.0f, 0.0f, 250.0f);
	const auto Shows = [&W, Camera](const AChronosEnemyBase* Target)
	{
		return Target->ShouldShowOverhead(Camera, FRotator::ZeroRotator, W.Player);
	};
	TestTrue(TEXT("Visivel na frente"), Shows(Other));
	Other->SetActorLocation(FVector(3000.0f, 0.0f, 0.0f));
	TestFalse(TEXT("Some longe"), Shows(Other));
	Other->SetActorLocation(FVector(-600.0f, 0.0f, 0.0f));
	TestFalse(TEXT("Some atras da camera"), Shows(Other));

	// O componente cria o widget do WBP e o inimigo o alimenta sozinho.
	W.Advance(20);
	const UChronosEnemyOverheadWidget* Real = Enemy->GetOverheadWidget();
	TestNotNull(TEXT("Widget criado"), Real);
	if (Real)
	{
		TestEqual(TEXT("Widget atualizado"), Real->HealthBar->GetPercent(), 0.75f);
	}

	TestTrue(TEXT("Morre"), Enemy->ApplyDamage(1000.0f));
	TestFalse(TEXT("Some ao morrer"), Shows(Enemy));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatFeedbackTextTest, "ChronosEdge.UI.CombatFeedbackText", UITestFlags)
bool FCombatFeedbackTextTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	UChronosHUDWidget* HUD = CreateWidget<UChronosHUDWidget>(W.World);
	HUD->CombatFeedbackText = NewObject<UTextBlock>(HUD);
	HUD->BindToPlayer(Combat, W.Player->GetChronosComponent(), nullptr);
	TestTrue(TEXT("Vazio no inicio"), HUD->CombatFeedbackText->GetText().IsEmpty());

	Combat->ReceiveHit(10.0f, nullptr);
	HUD->RefreshValues();
	TestEqual(TEXT("Aviso de dano"), HUD->CombatFeedbackText->GetText().ToString(), FString(TEXT("DANO")));
	TestEqual(TEXT("Opaco"), HUD->CombatFeedbackText->GetRenderOpacity(), 1.0f);

	W.Advance(800);
	HUD->RefreshValues();
	TestTrue(TEXT("Sumindo"), HUD->CombatFeedbackText->GetRenderOpacity() < 1.0f);
	W.Advance(300);
	HUD->RefreshValues();
	TestTrue(TEXT("Limpo"), HUD->CombatFeedbackText->GetText().IsEmpty());
	return true;
}

#endif
