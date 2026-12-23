#include "World/ChronosFallVolume.h"

#include "Character/ChronosPlayerCharacter.h"
#include "Combat/ChronosCombatComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AChronosFallVolume::AChronosFallVolume()
{
	PrimaryActorTick.bCanEverTick = true;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(500.0f, 500.0f, 250.0f));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetCanEverAffectNavigation(false);
	RootComponent = Box;
}

void AChronosFallVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// O jogador do template (Blueprint) e o dos testes sao Characters; nao exigir a classe C++.
	const ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player)
	{
		return;
	}

	const UChronosCombatComponent* Combat = Player->FindComponentByClass<UChronosCombatComponent>();
	if (Combat && Combat->IsDead())
	{
		return;
	}

	// O primeiro ponto e o de nascimento, mesmo que ele fique perto de uma borda.
	if (!SafeLocation.IsSet()
		|| (Player->GetCharacterMovement()->IsMovingOnGround() && HasFloorAround(*Player)))
	{
		SafeLocation = Player->GetActorLocation();
	}
}

bool AChronosFallVolume::HasFloorAround(const ACharacter& Character) const
{
	const FVector Center = Character.GetActorLocation();
	const float Depth = Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 60.0f;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(ChronosSafeFloor), false, &Character);
	const FVector Offsets[] = {
		FVector(SafeEdgeMargin, 0.0f, 0.0f), FVector(-SafeEdgeMargin, 0.0f, 0.0f),
		FVector(0.0f, SafeEdgeMargin, 0.0f), FVector(0.0f, -SafeEdgeMargin, 0.0f)
	};

	for (const FVector& Offset : Offsets)
	{
		const FVector Start = Center + Offset;
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(
			Hit, Start, Start - FVector(0.0f, 0.0f, Depth), ECC_Visibility, Params))
		{
			return false;
		}
	}
	return true;
}

void AChronosFallVolume::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (AChronosEnemyBase* Enemy = Cast<AChronosEnemyBase>(OtherActor))
	{
		Enemy->ApplyDamage(Enemy->GetHealth());
		return;
	}

	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (Character && Character->IsPlayerControlled())
	{
		ReturnToSafety(*Character);
	}
}

void AChronosFallVolume::ReturnToSafety(ACharacter& Character) const
{
	if (!SafeLocation.IsSet())
	{
		return;
	}

	// Um dash em andamento levaria o jogador de volta para o vao.
	if (UChronosCombatComponent* Combat = Character.FindComponentByClass<UChronosCombatComponent>())
	{
		Combat->StopDash();
		Combat->ResetAirDash();
	}
	Character.GetCharacterMovement()->StopMovementImmediately();
	Character.TeleportTo(SafeLocation.GetValue(), Character.GetActorRotation(), false, true);
}
