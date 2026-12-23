#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosCrystalComponent.h"
#include "Engine/StaticMesh.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags CrystalTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	UChronosCrystalData* LoadCrystal(const TCHAR* Name)
	{
		return LoadObject<UChronosCrystalData>(nullptr,
			*FString::Printf(TEXT("/Game/ChronosEdge/Combat/Crystals/DA_Crystal_%s"), Name));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrystalAssetsTest, "ChronosEdge.Crystal.AssetsAndSlots", CrystalTestFlags)
bool FCrystalAssetsTest::RunTest(const FString& Parameters)
{
	UChronosCrystalData* Blue = LoadCrystal(TEXT("Azul"));
	UChronosCrystalData* White = LoadCrystal(TEXT("Branco"));
	UChronosCrystalData* Red = LoadCrystal(TEXT("Vermelho"));
	if (!TestTrue(TEXT("Os tres assets"), Blue && White && Red))
	{
		return false;
	}
	TestTrue(TEXT("Malhas"), Blue->Mesh && White->Mesh && Red->Mesh);
	TestEqual(TEXT("Azul"), Blue->PerfectParryChronosBonus, 10.0f);
	TestEqual(TEXT("Branco"), White->ExtraAirDashes, 1);
	TestEqual(TEXT("Vermelho"), Red->ShieldDamageBonus, 0.25f);

	FLockOnWorld W;
	UChronosCrystalComponent* Crystals = W.Player->GetCrystalComponent();
	TestNull(TEXT("Comeca vazio"), Crystals->GetEquipped(EChronosCrystalType::Temporal));
	Crystals->Equip(Blue);
	Crystals->Equip(White);
	Crystals->Equip(Red);
	TestTrue(TEXT("Um por eixo, juntos"), Crystals->GetEquipped(EChronosCrystalType::Temporal) == Blue
		&& Crystals->GetEquipped(EChronosCrystalType::Kinetic) == White
		&& Crystals->GetEquipped(EChronosCrystalType::Rupture) == Red);
	Crystals->Unequip(EChronosCrystalType::Kinetic);
	TestNull(TEXT("Removido"), Crystals->GetEquipped(EChronosCrystalType::Kinetic));
	TestEqual(TEXT("Sem o Branco"), Crystals->GetExtraAirDashes(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrystalTemporalTest, "ChronosEdge.Crystal.TemporalParry", CrystalTestFlags)
bool FCrystalTemporalTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	UChronosComponent* Chronos = W.Player->GetChronosComponent();

	TestTrue(TEXT("Parry"), Combat->StartParry());
	Combat->ReceiveHit(20.0f, nullptr);
	TestEqual(TEXT("Sem cristal: +25"), Chronos->GetChronos(), 25.0f);

	W.Player->GetCrystalComponent()->Equip(LoadCrystal(TEXT("Azul")));
	W.Advance(600);
	TestTrue(TEXT("Parry"), Combat->StartParry());
	Combat->ReceiveHit(20.0f, nullptr);
	TestEqual(TEXT("Com o Azul: +35"), Chronos->GetChronos(), 60.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrystalKineticTest, "ChronosEdge.Crystal.KineticAirDash", CrystalTestFlags)
bool FCrystalKineticTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);

	TestTrue(TEXT("1o dash"), Combat->Dodge());
	TestFalse(TEXT("Sem cristal: so um"), Combat->Dodge());

	W.Player->GetCrystalComponent()->Equip(LoadCrystal(TEXT("Branco")));
	Combat->ResetAirDash();
	TestTrue(TEXT("1o dash"), Combat->Dodge());
	TestTrue(TEXT("2o dash"), Combat->Dodge());
	TestFalse(TEXT("Nao ha 3o"), Combat->Dodge());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrystalRuptureTest, "ChronosEdge.Crystal.RuptureShield", CrystalTestFlags)
bool FCrystalRuptureTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	AChronosEnemyBase* Plain = W.SpawnEnemy(150.0f, 0.0f);
	AChronosEnemyBase* Shielded = W.SpawnEnemy(150.0f, 200.0f);
	Shielded->bHasShield = true;
	W.Player->GetCrystalComponent()->Equip(LoadCrystal(TEXT("Vermelho")));

	Combat->ApplyHeavyHit(Plain);
	TestEqual(TEXT("Sem Escudo: dano normal"), Plain->GetHealth(), Plain->MaxHealth - 40.0f);
	Combat->ApplyHeavyHit(Shielded);
	TestEqual(TEXT("Com Escudo: +25%"), Shielded->GetHealth(), Shielded->MaxHealth - 50.0f);
	return true;
}

#endif
