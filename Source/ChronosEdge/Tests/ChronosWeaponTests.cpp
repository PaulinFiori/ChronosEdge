#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimMontage.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosWeaponComponent.h"
#include "Combat/ChronosWeaponData.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags WeaponTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	UChronosWeaponData* MakeWeapon(float LightDamage, float HeavyDamage, float Range, float Cooldown)
	{
		UChronosWeaponData* Weapon = NewObject<UChronosWeaponData>();
		Weapon->LightDamage = LightDamage;
		Weapon->HeavyDamage = HeavyDamage;
		Weapon->AttackRange = Range;
		Weapon->AttackCooldown = Cooldown;
		return Weapon;
	}

	/** Jogador com os dois slots cheios e um inimigo a frente. */
	struct FWeaponWorld
	{
		FLockOnWorld Base;
		UChronosCombatComponent* Combat = nullptr;
		UChronosWeaponComponent* Weapons = nullptr;
		AChronosEnemyBase* Enemy = nullptr;
		UChronosWeaponData* Katana = MakeWeapon(14.0f, 35.0f, 190.0f, 0.35f);
		UChronosWeaponData* Hammer = MakeWeapon(18.0f, 45.0f, 230.0f, 0.70f);

		FWeaponWorld()
		{
			Combat = Base.Player->GetCombatComponent();
			Weapons = Base.Player->GetWeaponComponent();
			Weapons->SetWeapon(0, Katana);
			Weapons->SetWeapon(1, Hammer);
			Enemy = Base.SpawnEnemy(150.0f, 0.0f);
			// Os hitstops congelariam o jogador no meio das contas.
			Combat->HitstopDuration = 0.0f;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSlotsTest, "ChronosEdge.Weapons.SlotsAndCooldown", WeaponTestFlags)
bool FWeaponSlotsTest::RunTest(const FString& Parameters)
{
	FWeaponWorld W;

	TestTrue(TEXT("Comeca na Katana"), W.Weapons->GetActiveWeapon() == W.Katana);
	TestTrue(TEXT("Primeira troca"), W.Weapons->SwapWeapon());
	TestTrue(TEXT("Martelo"), W.Weapons->GetActiveWeapon() == W.Hammer);
	TestFalse(TEXT("No mesmo instante"), W.Weapons->SwapWeapon());
	W.Base.Advance(1400);
	TestFalse(TEXT("1,4 s: em recarga"), W.Weapons->SwapWeapon());
	W.Base.Advance(110);
	TestTrue(TEXT("1,51 s: troca"), W.Weapons->SwapWeapon());
	TestTrue(TEXT("So 2 slots: volta a Katana"), W.Weapons->GetActiveWeapon() == W.Katana);

	W.Weapons->SetWeapon(2, W.Hammer);
	TestEqual(TEXT("Nao existe terceiro slot"), W.Weapons->Loadout.Num(), 2);
	W.Base.Advance(1600);
	W.Weapons->SetWeapon(1, nullptr);
	TestFalse(TEXT("Outro slot vazio"), W.Weapons->SwapWeapon());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponStatsTest, "ChronosEdge.Weapons.StatsAndSwapBonus", WeaponTestFlags)
bool FWeaponStatsTest::RunTest(const FString& Parameters)
{
	FWeaponWorld W;

	// O Espadachim tem 120 de HP: os golpes abaixo somam menos que isso.
	const float Start = W.Enemy->GetHealth();
	TestEqual(TEXT("Alcance da Katana"), W.Combat->AttackRange, 190.0f);
	W.Combat->ApplyHeavyHit(W.Enemy);
	TestEqual(TEXT("Sem troca, sem bonus"), W.Enemy->GetHealth(), Start - 35.0f);

	W.Weapons->SwapWeapon();
	TestEqual(TEXT("Alcance do Martelo"), W.Combat->AttackRange, 230.0f);
	TestEqual(TEXT("Intervalo do Martelo"), W.Combat->LightAttackCooldown, 0.70f);
	W.Combat->ApplyHeavyHit(W.Enemy);
	TestEqual(TEXT("Primeiro golpe: +20%"), W.Enemy->GetHealth(), Start - 35.0f - 54.0f);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Segundo golpe: sem bonus"), W.Enemy->GetHealth(), Start - 35.0f - 54.0f - 18.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponComboTest, "ChronosEdge.Weapons.SwapKeepsCombo", WeaponTestFlags)
bool FWeaponComboTest::RunTest(const FString& Parameters)
{
	FWeaponWorld W;

	W.Combat->ApplyLightHit(W.Enemy);
	W.Base.Advance(300);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Etapa 2"), W.Combat->GetComboStep(), 2);

	W.Weapons->SwapWeapon();
	TestEqual(TEXT("A troca mantem a etapa"), W.Combat->GetComboStep(), 2);
	W.Base.Advance(300);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Continua na etapa 3"), W.Combat->GetComboStep(), 3);
	W.Base.Advance(900);
	W.Combat->ApplyLightHit(W.Enemy);
	TestEqual(TEXT("Depois da ultima, volta a 1"), W.Combat->GetComboStep(), 1);

	// Katana: a janela do golpe fecha 0,65 s depois dele, mesmo trocando para o Martelo.
	W.Base.Advance(1100);
	W.Weapons->SwapWeapon();
	W.Base.Advance(1600);
	W.Combat->ApplyLightHit(W.Enemy);
	W.Base.Advance(500);
	W.Weapons->SwapWeapon();
	W.Base.Advance(200);
	TestEqual(TEXT("A troca nao estende o combo"), W.Combat->GetComboStep(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponMontageTest, "ChronosEdge.Weapons.SwingMontages", WeaponTestFlags)
bool FWeaponMontageTest::RunTest(const FString& Parameters)
{
	FWeaponWorld W;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		W.Katana->LightMontages.Add(NewObject<UAnimMontage>());
	}
	W.Hammer->HeavyMontage = NewObject<UAnimMontage>();

	W.Combat->LightAttack();
	TestTrue(TEXT("Primeiro golpe"), W.Weapons->GetLastSwingMontage() == W.Katana->LightMontages[0]);
	W.Base.Advance(400);
	W.Combat->LightAttack();
	TestTrue(TEXT("Segundo golpe"), W.Weapons->GetLastSwingMontage() == W.Katana->LightMontages[1]);
	W.Base.Advance(400);
	W.Combat->LightAttack();
	TestTrue(TEXT("Terceiro golpe"), W.Weapons->GetLastSwingMontage() == W.Katana->LightMontages[2]);
	W.Base.Advance(1600);
	W.Weapons->SwapWeapon();
	W.Combat->HeavyAttack();
	TestTrue(TEXT("Pesado do Martelo"), W.Weapons->GetLastSwingMontage() == W.Hammer->HeavyMontage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponHoldAttackTest, "ChronosEdge.Weapons.HoldForHeavy", WeaponTestFlags)
bool FWeaponHoldAttackTest::RunTest(const FString& Parameters)
{
	FWeaponWorld W;
	AChronosPlayerCharacter* Player = W.Base.Player;
	const float Start = W.Enemy->GetHealth();

	Player->PressAttack();
	W.Base.Advance(100);
	TestEqual(TEXT("Apertado: nada ainda"), W.Enemy->GetHealth(), Start);
	Player->ReleaseAttack();
	TestEqual(TEXT("Solto rapido: leve"), W.Enemy->GetHealth(), Start - 14.0f);

	W.Base.Advance(1000);
	Player->PressAttack();
	W.Base.Advance(350);
	TestEqual(TEXT("Segurado: pesado sem soltar"), W.Enemy->GetHealth(), Start - 14.0f - 35.0f);
	Player->ReleaseAttack();
	TestEqual(TEXT("Soltar depois nao ataca de novo"), W.Enemy->GetHealth(), Start - 49.0f);

	W.Base.Advance(1000);
	Player->PressAttack();
	Player->CancelAttackCharge();
	W.Base.Advance(400);
	Player->ReleaseAttack();
	TestEqual(TEXT("Carga cancelada: nada"), W.Enemy->GetHealth(), Start - 49.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrouchTest, "ChronosEdge.Movement.Crouch", WeaponTestFlags)
bool FCrouchTest::RunTest(const FString& Parameters)
{
	FWeaponWorld W;
	AChronosPlayerCharacter* Player = W.Base.Player;
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	TestEqual(TEXT("Metade da velocidade"), Movement->MaxWalkSpeedCrouched, Movement->MaxWalkSpeed * 0.5f);

	Player->StartCrouch();
	TestTrue(TEXT("Agacha"), Movement->bWantsToCrouch);
	Player->StopCrouch();
	TestFalse(TEXT("Soltou: levanta"), Movement->bWantsToCrouch);

	Player->StartCrouch();
	Player->PressAttack();
	TestFalse(TEXT("Atacar levanta"), Movement->bWantsToCrouch);
	Player->CancelAttackCharge();

	Player->StartCrouch();
	Player->Jump();
	TestFalse(TEXT("Pular levanta"), Movement->bWantsToCrouch);
	return true;
}

#endif
