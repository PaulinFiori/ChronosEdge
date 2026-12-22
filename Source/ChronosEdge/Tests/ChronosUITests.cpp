#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Tests/ChronosTestWorld.h"
#include "UI/ChronosDeathScreenWidget.h"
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
	TestEqual(TEXT("Gancho pronto"), HUD->GrappleText->GetText().ToString(), FString(TEXT("PRONTO")));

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
	TestEqual(TEXT("Recarga no inicio"), HUD->GrappleText->GetText().ToString(), FString(TEXT("2.0s")));
	W.Advance(2100);
	TestEqual(TEXT("Recarga no fim"), HUD->GrappleText->GetText().ToString(), FString(TEXT("PRONTO")));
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

#endif
