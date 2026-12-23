#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Enemies/ChronosEnemyAIController.h"
#include "Enemies/ChronosEnemyDrone.h"
#include "Enemies/ChronosProjectile.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags DroneTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Topo do chao de teste: os pes do jogador, que esta na origem com meia altura 88. */
	constexpr float FloorTop = -88.0f;

	void SpawnFloor(FLockOnWorld& W)
	{
		AStaticMeshActor* Floor = W.World->SpawnActor<AStaticMeshActor>(FVector(0.0f, 0.0f, FloorTop - 50.0f),
			FRotator::ZeroRotator);
		UStaticMeshComponent* Mesh = Floor->GetStaticMeshComponent();
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Mesh->SetCollisionObjectType(ECC_WorldStatic);
		Floor->SetActorScale3D(FVector(100.0f, 100.0f, 1.0f));
	}

	AChronosEnemyDrone* SpawnDrone(FLockOnWorld& W, const FVector& Location)
	{
		return W.World->SpawnActor<AChronosEnemyDrone>(Location, FRotator::ZeroRotator);
	}

	void ActivateChronos(FLockOnWorld& W)
	{
		UChronosComponent* Chronos = W.Player->GetChronosComponent();
		Chronos->DrainRatePerSecond = 0.0f;
		Chronos->AddChronos(100.0f);
		Chronos->TryActivate();
	}

	AChronosProjectile* FindProjectile(const FLockOnWorld& W)
	{
		TActorIterator<AChronosProjectile> It(W.World);
		return It ? *It : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroneHoverTest, "ChronosEdge.Drone.SpawnAndHover", DroneTestFlags)
bool FDroneHoverTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	SpawnFloor(W);
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(600.0f, 0.0f, 50.0f));
	Drone->bAutoAttack = false;

	TestEqual(TEXT("HP do Drone"), Drone->GetHealth(), 60.0f);
	TestEqual(TEXT("Dano do Drone"), Drone->AttackDamage, 12.0f);
	TestEqual(TEXT("Nome"), Drone->DisplayName.ToString(), FString(TEXT("Drone")));
	TestTrue(TEXT("Alvo aereo"), Drone->bIsAerialTarget);
	TestNotNull(TEXT("Controller de aggro/leash"), Cast<AChronosEnemyAIController>(Drone->GetController()));
	TestEqual(TEXT("Voando"), static_cast<int32>(Drone->GetCharacterMovement()->MovementMode), static_cast<int32>(MOVE_Flying));

	W.Advance(100);
	// 300 cm/s: subiu 30 cm em 0,1 s.
	TestEqual(TEXT("Sobe aos poucos"), static_cast<float>(Drone->GetActorLocation().Z), 80.0f, 5.0f);
	W.Advance(1500);
	const float Hover = FloorTop + Drone->HoverHeight;
	TestEqual(TEXT("Altura acima do chao"), static_cast<float>(Drone->GetActorLocation().Z), Hover, 2.0f);

	// Pular nao faz o Drone subir junto.
	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	W.Player->GetCharacterMovement()->GravityScale = 0.0f;
	W.Player->SetActorLocation(FVector(0.0f, 0.0f, 300.0f));
	W.Advance(500);
	TestEqual(TEXT("Jogador no ar: mantem"), static_cast<float>(Drone->GetActorLocation().Z), Hover, 2.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroneAggroTest, "ChronosEdge.Drone.AggroLeashAndChronos", DroneTestFlags)
bool FDroneAggroTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	SpawnFloor(W);
	const float Hover = FloorTop + 350.0f;
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(1200.0f, 0.0f, Hover));
	Drone->bAutoAttack = false;
	const AChronosEnemyAIController* AI = Cast<AChronosEnemyAIController>(Drone->GetController());

	W.Advance(500);
	TestFalse(TEXT("Fora do aggro"), AI->IsChasing());
	TestEqual(TEXT("Fica no posto"), static_cast<float>(Drone->GetActorLocation().X), 1200.0f, 1.0f);

	W.Player->SetActorLocation(FVector(400.0f, 0.0f, 0.0f)); // 800 cm na horizontal
	Drone->SetActorLocation(FVector(1600.0f, 0.0f, Hover));
	W.Advance(100);
	TestFalse(TEXT("1200 cm: ainda fora do aggro"), AI->IsChasing());
	Drone->SetActorLocation(FVector(1200.0f, 0.0f, Hover));
	W.Advance(20);
	TestTrue(TEXT("Dentro do aggro: persegue"), AI->IsChasing());

	ActivateChronos(W);
	double Before = Drone->GetActorLocation().X;
	W.Advance(100);
	// 400 cm/s x 0.3 x 0.1 s.
	TestEqual(TEXT("Voo na escala do Chronos"), static_cast<float>(Before - Drone->GetActorLocation().X), 12.0f, 2.0f);
	W.Player->GetChronosComponent()->DeactivateChronos();
	W.Advance(1000);
	TestEqual(TEXT("Para perto da distancia preferida"),
		static_cast<float>(Drone->GetActorLocation().X - 400.0f), 650.0f, 10.0f);

	W.Player->SetActorLocation(FVector(850.0f, 0.0f, 0.0f)); // 200 cm: recua
	Before = Drone->GetActorLocation().X;
	W.Advance(300);
	TestTrue(TEXT("Recua"), Drone->GetActorLocation().X > Before + 100.0);

	W.Player->SetActorLocation(FVector(-1500.0f, 0.0f, 0.0f));
	W.Advance(20);
	TestFalse(TEXT("Leash"), AI->IsChasing());
	W.Advance(3000);
	TestEqual(TEXT("Volta ao posto"), static_cast<float>(Drone->GetActorLocation().X), 1200.0f, 2.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroneShotTest, "ChronosEdge.Drone.ShotUnderChronos", DroneTestFlags)
bool FDroneShotTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(600.0f, 0.0f, 262.0f));
	Drone->GetCharacterMovement()->DisableMovement();
	ActivateChronos(W);

	// Telegrafia de 0.6 s a 0.3x = 2 s reais.
	W.Advance(1800);
	TestTrue(TEXT("1.8 s: telegrafando"), Drone->IsAttacking());
	TestNull(TEXT("Sem projetil antes da hora"), FindProjectile(W));
	W.Advance(300);
	AChronosProjectile* Projectile = FindProjectile(W);
	if (!TestNotNull(TEXT("Disparou"), Projectile))
	{
		return false;
	}
	TestEqual(TEXT("Projetil a 0.3"), Projectile->CustomTimeDilation, 0.3f);
	TestTrue(TEXT("Mira para baixo"), Projectile->GetActorRotation().Pitch < -15.0);

	W.Player->GetChronosComponent()->DeactivateChronos();
	W.Advance(800);
	TestEqual(TEXT("Dano do Drone"), W.Player->GetCombatComponent()->GetHealth(), 88.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDronePullTest, "ChronosEdge.Drone.GrapplePull", DroneTestFlags)
bool FDronePullTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	SpawnFloor(W);
	UGrappleComponent* Grapple = NewObject<UGrappleComponent>(W.Player);
	Grapple->RegisterComponent();
	Grapple->bDrawDebug = false;
	UChronosCombatComponent* Combat = W.Player->GetCombatComponent();
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(700.0f, 0.0f, FloorTop + 350.0f));
	Drone->bAutoAttack = false;
	W.Advance(20);

	TestFalse(TEXT("Alto demais para o golpe"), Combat->LightAttack());
	W.Advance(500);
	TestTrue(TEXT("Telegrafando"), Drone->StartTestAttack(W.Player));
	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Puxa o Drone"), Grapple->TryGrapple());
	TestTrue(TEXT("Sendo puxado"), Drone->IsBeingPulled());
	TestFalse(TEXT("Ataque interrompido"), Drone->IsAttacking());

	W.Advance(600);
	TestFalse(TEXT("Chegou"), Drone->IsBeingPulled());
	TestEqual(TEXT("Para a 180 cm"), static_cast<float>(FVector::Dist2D(Drone->GetActorLocation(), W.Player->GetActorLocation())), 180.0f, 2.0f);
	TestEqual(TEXT("Na altura do jogador"), static_cast<float>(Drone->GetActorLocation().Z), 0.0f, 2.0f);
	TestTrue(TEXT("STAGGER"), Drone->IsStaggered());
	TestFalse(TEXT("Nao ataca atordoado"), Drone->StartTestAttack(W.Player));
	TestTrue(TEXT("Golpe pesado alcanca"), Combat->HeavyAttack());
	TestTrue(TEXT("Finalizador mata"), !IsValid(Drone) || Drone->IsDead());

	// Sem o golpe: o stagger passa e ele volta a subir.
	AChronosEnemyDrone* Second = SpawnDrone(W, FVector(700.0f, 0.0f, FloorTop + 350.0f));
	Second->bAutoAttack = false;
	TestTrue(TEXT("Dano de postura"), !Second->ApplyPostureDamage(30.0f));
	TestTrue(TEXT("Puxao direto"), Second->StartPull(W.Player, 180.0f, 1600.0f, 0.35f));
	W.Advance(2500);
	TestFalse(TEXT("Stagger acabou"), Second->IsStaggered());
	TestEqual(TEXT("Stagger do puxao nao restaura postura"), Second->GetPosture(), 70.0f);
	TestTrue(TEXT("Voltou a subir"), Second->GetActorLocation().Z > 200.0);

	// Quase em cima do jogador tambem vale puxar.
	Second->SetActorLocation(FVector(100.0f, 0.0f, 260.0f));
	TestTrue(TEXT("Puxavel por cima"), Second->CanBePulledFrom(*W.Player, 180.0f, 10.0f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroneDeathTest, "ChronosEdge.Drone.Death", DroneTestFlags)
bool FDroneDeathTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	SpawnFloor(W);
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(700.0f, 0.0f, FloorTop + 350.0f));
	Drone->bAutoAttack = false;
	W.Advance(20);
	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Travou no Drone"), W.LockOn->GetTarget() == Drone);

	Drone->ApplyHitstop(0.1f);
	TestTrue(TEXT("Morre"), Drone->ApplyDamage(Drone->MaxHealth));
	TestTrue(TEXT("Ainda existe para cair"), IsValid(Drone));
	TestEqual(TEXT("Hitstop nao congela a queda"), Drone->CustomTimeDilation, 1.0f);
	TestFalse(TEXT("Widget escondido"), Drone->GetOverheadComponent()->IsVisible());
	TestEqual(TEXT("Jogador atravessa"),
		static_cast<int32>(Drone->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Pawn)), static_cast<int32>(ECR_Ignore));

	const double Before = Drone->GetActorLocation().Z;
	W.Advance(400);
	TestTrue(TEXT("Caindo"), Drone->GetActorLocation().Z < Before - 30.0);
	TestFalse(TEXT("Lock-on solto"), W.LockOn->IsLockedOn());
	W.LockOn->ToggleLockOn();
	TestFalse(TEXT("Nao trava no morto"), W.LockOn->IsLockedOn());
	W.Advance(1300);
	TestFalse(TEXT("Some"), IsValid(Drone));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroneCameraTest, "ChronosEdge.LockOn.AerialCameraArm", DroneTestFlags)
bool FDroneCameraTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	USpringArmComponent* Arm = NewObject<USpringArmComponent>(W.Player);
	Arm->SetupAttachment(W.Player->GetRootComponent());
	Arm->RegisterComponent();
	Arm->TargetArmLength = 400.0f;

	AChronosEnemyBase* Ground = W.SpawnEnemy(600.0f, 0.0f);
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(800.0f, 0.0f, 200.0f));
	Drone->GetCharacterMovement()->DisableMovement();
	Drone->bAutoAttack = false;

	W.LockOn->ToggleLockOn();
	TestTrue(TEXT("Trava no terrestre"), W.LockOn->GetTarget() == Ground);
	W.Advance(500);
	TestEqual(TEXT("Terrestre: sem mudanca"), Arm->TargetArmLength, 400.0f);

	W.LockOn->SwitchTarget(true);
	TestTrue(TEXT("Trocou para o Drone"), W.LockOn->GetTarget() == Drone);
	W.Advance(100);
	TestTrue(TEXT("Afasta suavemente"), Arm->TargetArmLength > 420.0f && Arm->TargetArmLength < 600.0f);
	W.Advance(2000);
	TestEqual(TEXT("Aereo: afastado"), Arm->TargetArmLength, 650.0f, 1.0f);

	W.LockOn->SwitchTarget(false);
	W.Advance(2000);
	TestEqual(TEXT("De volta ao terrestre"), Arm->TargetArmLength, 400.0f, 0.5f);

	W.LockOn->SwitchTarget(true);
	W.Advance(2000);
	W.LockOn->Unlock();
	W.Advance(100);
	TestTrue(TEXT("Volta suavemente ao soltar"), Arm->TargetArmLength < 640.0f && Arm->TargetArmLength > 400.0f);
	W.Advance(2000);
	TestEqual(TEXT("Solto: normal"), Arm->TargetArmLength, 400.0f, 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDroneVisualTest, "ChronosEdge.Drone.ModelAndPropellers", DroneTestFlags)
bool FDroneVisualTest::RunTest(const FString& Parameters)
{
	FLockOnWorld W;
	AChronosEnemyDrone* Drone = SpawnDrone(W, FVector(600.0f, 0.0f, 262.0f));
	Drone->GetCharacterMovement()->DisableMovement();
	Drone->bAutoAttack = false;

	const UStaticMesh* Body = Drone->GetBodyComponent()->GetStaticMesh();
	if (!TestNotNull(TEXT("Corpo"), Body) || !TestEqual(TEXT("Quatro helices"), Drone->GetPropellers().Num(), 4))
	{
		return false;
	}
	int32 Triangles = Body->GetNumTriangles(0);
	for (const UStaticMeshComponent* Propeller : Drone->GetPropellers())
	{
		if (!TestNotNull(TEXT("Malha da helice"), Propeller->GetStaticMesh().Get()))
		{
			return false;
		}
		Triangles += Propeller->GetStaticMesh()->GetNumTriangles(0);
	}
	TestTrue(FString::Printf(TEXT("20 a 40 mil triangulos (%d)"), Triangles), Triangles >= 20000 && Triangles <= 40000);

	const UStaticMeshComponent* First = Drone->GetPropellers()[0];
	const auto SpinDegrees = [&W, First](int32 Milliseconds)
	{
		const double Before = First->GetRelativeRotation().Yaw;
		W.Advance(Milliseconds);
		return static_cast<float>(FMath::Abs(FMath::FindDeltaAngleDegrees(Before, First->GetRelativeRotation().Yaw)));
	};

	Drone->PropellerSpinSpeed = 1000.0f;
	TestEqual(TEXT("Gira"), SpinDegrees(100), 100.0f, 1.0f);
	ActivateChronos(W);
	TestEqual(TEXT("Gira a 0.3 no Chronos"), SpinDegrees(100), 30.0f, 1.0f);
	Drone->ApplyDamage(Drone->MaxHealth);
	TestEqual(TEXT("Morto: para"), SpinDegrees(100), 0.0f, 0.1f);
	return true;
}

#endif
