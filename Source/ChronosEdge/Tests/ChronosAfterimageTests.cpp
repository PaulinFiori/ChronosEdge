#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimSequence.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "Feedback/ChronosAfterimage.h"
#include "Feedback/ChronosFeedbackComponent.h"
#include "Materials/MaterialInterface.h"
#include "Tests/ChronosTestWorld.h"

namespace
{
	constexpr EAutomationTestFlags AfterimageTestFlags =
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** O jogador nativo nao tem malha nem material: recebe os do Blueprint. */
	struct FAfterimageWorld : FLockOnWorld
	{
		UChronosCombatComponent* Combat = nullptr;
		UChronosFeedbackComponent* Feedback = nullptr;
		USkeletalMeshComponent* Body = nullptr;

		FAfterimageWorld()
		{
			Combat = Player->GetCombatComponent();
			Feedback = Player->GetFeedbackComponent();
			Feedback->AfterimageMaterial = LoadObject<UMaterialInterface>(nullptr,
				TEXT("/Game/ChronosEdge/Materials/M_ChronosAfterimage.M_ChronosAfterimage"));
			Body = Player->GetMesh();
			Body->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,
				TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")));
		}

		TArray<AChronosAfterimage*> Ghosts() const
		{
			TArray<AChronosAfterimage*> Result;
			for (TActorIterator<AChronosAfterimage> It(World); It; ++It)
			{
				Result.Add(*It);
			}
			return Result;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAfterimageFadeTest, "ChronosEdge.Afterimage.SpawnFadeDestroy", AfterimageTestFlags)
bool FAfterimageFadeTest::RunTest(const FString& Parameters)
{
	FAfterimageWorld W;
	if (!TestNotNull(TEXT("Material"), W.Feedback->AfterimageMaterial.Get())
		|| !TestNotNull(TEXT("Malha"), W.Body->GetSkeletalMeshAsset()))
	{
		return false;
	}

	// Uma pose diferente da de referencia, para provar a copia.
	const FName Hand(TEXT("hand_r"));
	const FVector RefHand = W.Body->GetSocketLocation(Hand);
	W.Body->PlayAnimation(LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01")), false);
	W.Body->SetPosition(1.0f);
	W.Body->TickAnimation(0.0f, false);
	W.Body->RefreshBoneTransforms();
	W.Body->Stop();
	const FVector PosedHand = W.Body->GetSocketLocation(Hand);
	TestFalse(TEXT("A animacao mexeu a mao"), PosedHand.Equals(RefHand, 5.0));

	TestTrue(TEXT("Esquiva"), W.Combat->Dodge());
	TArray<AChronosAfterimage*> Ghosts = W.Ghosts();
	if (!TestEqual(TEXT("Um rastro"), Ghosts.Num(), 1))
	{
		return false;
	}
	AChronosAfterimage* Ghost = Ghosts[0];
	UPoseableMeshComponent* Mesh = Ghost->GetMesh();
	TestTrue(TEXT("Mesma pose"), Mesh->GetSocketLocation(Hand).Equals(PosedHand, 1.0));
	TestTrue(TEXT("Sem colisao"), Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	TestFalse(TEXT("Sem sombra"), Mesh->CastShadow != 0);
	TestTrue(TEXT("Na origem"), Ghost->GetActorLocation().Equals(W.Body->GetComponentLocation(), 0.1));
	TestEqual(TEXT("Material aplicado"), Mesh->GetMaterial(0)->GetMaterial(), W.Feedback->AfterimageMaterial->GetMaterial());
	TestEqual(TEXT("Comeca cheio"), Ghost->GetOpacity(), 1.0f);

	const FVector Origin = Ghost->GetActorLocation();
	W.Player->SetActorLocation(FVector(400.0f, 0.0f, 0.0f));
	W.Advance(170);
	TestTrue(TEXT("Fica na origem"), Ghost->GetActorLocation().Equals(Origin, 0.1));
	TestEqual(TEXT("Na metade"), Ghost->GetOpacity(), 0.5f, 0.1f);
	W.Advance(250);
	TestEqual(TEXT("Destruido"), W.Ghosts().Num(), 0);

	// O dash aereo tambem deixa rastro.
	W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	TestTrue(TEXT("Dash aereo"), W.Combat->Dodge());
	TestEqual(TEXT("Rastro no ar"), W.Ghosts().Num(), 1);

	const UClass* Blueprint = LoadClass<AChronosPlayerCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (TestNotNull(TEXT("Blueprint do jogador"), Blueprint))
	{
		TestNotNull(TEXT("Material no Blueprint"), GetDefault<AChronosPlayerCharacter>(const_cast<UClass*>(Blueprint))
			->GetFeedbackComponent()->AfterimageMaterial.Get());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAfterimageNullTest, "ChronosEdge.Afterimage.MissingAssets", AfterimageTestFlags)
bool FAfterimageNullTest::RunTest(const FString& Parameters)
{
	{
		FAfterimageWorld W;
		W.Feedback->AfterimageMaterial = nullptr;
		TestTrue(TEXT("Esquiva sem material"), W.Combat->Dodge());
		TestTrue(TEXT("Perfeita sem material"),
			W.Combat->ReceiveHit(10.0f, nullptr) == EChronosHitResult::PerfectDodged);
		TestEqual(TEXT("Nada criado"), W.Ghosts().Num(), 0);
	}
	{
		FAfterimageWorld W;
		W.Body->SetSkeletalMeshAsset(nullptr);
		TestTrue(TEXT("Esquiva sem malha"), W.Combat->Dodge());
		W.Combat->ReceiveHit(10.0f, nullptr);
		TestEqual(TEXT("Nada criado sem malha"), W.Ghosts().Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAfterimagePerfectTest, "ChronosEdge.Afterimage.PerfectDodge", AfterimageTestFlags)
bool FAfterimagePerfectTest::RunTest(const FString& Parameters)
{
	{
		FAfterimageWorld W;
		W.Combat->Dodge();
		const FVector Origin = W.Body->GetComponentLocation();
		W.Player->SetActorLocation(FVector(400.0f, 0.0f, 0.0f));
		W.Advance(100);
		W.Combat->ReceiveHit(10.0f, nullptr);

		TArray<AChronosAfterimage*> Ghosts = W.Ghosts();
		if (!TestEqual(TEXT("Rastro e segundo pulso"), Ghosts.Num(), 2))
		{
			return false;
		}
		for (const AChronosAfterimage* Ghost : Ghosts)
		{
			TestTrue(TEXT("Cor de Perfeita"), Ghost->GetColor().Equals(W.Feedback->PerfectAfterimageColor));
			TestEqual(TEXT("Fade reiniciado"), Ghost->GetOpacity(), 1.0f);
			TestTrue(TEXT("Na origem, nao no jogador"), Ghost->GetActorLocation().Equals(Origin, 0.1));
		}

		W.Combat->ReceiveHit(10.0f, nullptr);
		TestEqual(TEXT("Segundo golpe na janela nao repete"), W.Ghosts().Num(), 2);

		W.Advance(200);
		const double MaxScale = FMath::Max(Ghosts[0]->GetActorScale3D().Z, Ghosts[1]->GetActorScale3D().Z);
		TestTrue(TEXT("O pulso infla"), MaxScale > 1.05);
		W.Advance(300);
		TestEqual(TEXT("Ambos destruidos"), W.Ghosts().Num(), 0);
	}
	{
		// O dash aereo nao tem janela: um golpe fora dela nao destaca nada.
		FAfterimageWorld W;
		W.Player->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		W.Combat->Dodge();
		W.Combat->ReceiveHit(10.0f, nullptr);
		TestEqual(TEXT("Sem pulso no ar"), W.Ghosts().Num(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAfterimageLifecycleTest, "ChronosEdge.Afterimage.PauseChronosDeath", AfterimageTestFlags)
bool FAfterimageLifecycleTest::RunTest(const FString& Parameters)
{
	{
		FAfterimageWorld W;
		W.Player->GetChronosComponent()->AddChronos(60.0f);
		TestTrue(TEXT("Chronos ligado"), W.Player->GetChronosComponent()->TryActivate());
		W.Combat->Dodge();
		W.Advance(100);
		AChronosAfterimage* Ghost = W.Ghosts()[0];
		const float Opacity = Ghost->GetOpacity();

		W.Player->TogglePause();
		W.Advance(600);
		TestEqual(TEXT("Parado na pausa"), Ghost->GetOpacity(), Opacity);
		W.Player->TogglePause();

		W.Advance(350);
		TestEqual(TEXT("Some no tempo do jogador, mesmo no Chronos"), W.Ghosts().Num(), 0);
	}
	{
		FAfterimageWorld W;
		W.Combat->Dodge();
		W.Combat->DodgeWindow = 0.0f;
		W.Advance(20);
		W.Combat->ReceiveHit(1000.0f, nullptr);
		TestTrue(TEXT("Morreu"), W.Combat->IsDead());
		TestEqual(TEXT("A morte limpa o rastro"), W.Ghosts().Num(), 0);
	}
	{
		FAfterimageWorld W;
		W.Combat->Dodge();
		W.Player->Destroy();
		TestEqual(TEXT("Destruir o jogador limpa o rastro"), W.Ghosts().Num(), 0);
	}
	return true;
}

#endif
