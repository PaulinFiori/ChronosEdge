#include "Feedback/ChronosFeedbackComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Engine/World.h"
#include "Feedback/ChronosCameraShake.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

void UChronosFeedbackComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (UChronosCombatComponent* Combat = Owner->FindComponentByClass<UChronosCombatComponent>())
	{
		Combat->OnFeedbackCue.AddUniqueDynamic(this, &UChronosFeedbackComponent::PlayCue);
	}
	if (UChronosComponent* Chronos = Owner->FindComponentByClass<UChronosComponent>())
	{
		Chronos->OnChronosStateChanged.AddUniqueDynamic(this, &UChronosFeedbackComponent::HandleChronosStateChanged);
	}
	// O gancho vem do Blueprint filho.
	if (UGrappleComponent* Grapple = Owner->FindComponentByClass<UGrappleComponent>())
	{
		Grapple->OnGrappleFired.AddUniqueDynamic(this, &UChronosFeedbackComponent::HandleGrappleFired);
	}
}

void UChronosFeedbackComponent::PlayCue(EChronosFeedbackCue Cue, FVector Location)
{
	const UWorld* World = GetWorld();
	if (!World || World->IsPaused())
	{
		return;
	}
	++CueCounts.FindOrAdd(Cue);

	switch (Cue)
	{
	case EChronosFeedbackCue::LightHit:
		PlayShake(LightHitShake);
		PlayImpactSound(HitSound, Location);
		SpawnImpactEffect(ImpactEffect, Location);
		break;
	case EChronosFeedbackCue::HeavyHit:
		PlayShake(HeavyHitShake);
		PlayImpactSound(HeavyHitSound ? HeavyHitSound : HitSound, Location);
		SpawnImpactEffect(ImpactEffect, Location);
		break;
	case EChronosFeedbackCue::PerfectParry:
		PlayShake(ParryShake);
		PlayImpactSound(PerfectParrySound, Location);
		SpawnImpactEffect(ParryEffect, Location);
		break;
	case EChronosFeedbackCue::PerfectDodge:
		PlayImpactSound(PerfectDodgeSound, Location);
		break;
	case EChronosFeedbackCue::Stagger:
		PlayShake(StaggerShake);
		SpawnImpactEffect(ParryEffect, Location);
		break;
	case EChronosFeedbackCue::Damaged:
		PlayShake(DamagedShake);
		break;
	// Sons do proprio jogador: o Chronos nao muda o pitch.
	case EChronosFeedbackCue::ChronosOn:
		if (ChronosActivateSound)
		{
			UGameplayStatics::PlaySound2D(this, ChronosActivateSound);
		}
		break;
	case EChronosFeedbackCue::ChronosOff:
		if (ChronosDeactivateSound)
		{
			UGameplayStatics::PlaySound2D(this, ChronosDeactivateSound);
		}
		break;
	case EChronosFeedbackCue::Grapple:
		if (GrappleSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, GrappleSound, Location);
		}
		break;
	case EChronosFeedbackCue::Dodge:
		if (DodgeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DodgeSound, Location);
		}
		break;
	}
}

void UChronosFeedbackComponent::HandleChronosStateChanged(bool bChronosOn, float TimeScale)
{
	// O EndPlay do UChronosComponent desliga o Chronos; fim de nivel nao e um momento de jogo.
	if (GetOwner()->HasActorBegunPlay())
	{
		PlayCue(bChronosOn ? EChronosFeedbackCue::ChronosOn : EChronosFeedbackCue::ChronosOff, GetOwner()->GetActorLocation());
	}
}

void UChronosFeedbackComponent::HandleGrappleFired()
{
	PlayCue(EChronosFeedbackCue::Grapple, GetOwner()->GetActorLocation());
}

void UChronosFeedbackComponent::PlayShake(const FChronosShakeSettings& Settings) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (Settings.Scale <= 0.0f || !PlayerController || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	const TSubclassOf<UCameraShakeBase> ShakeClass =
		Settings.ShakeClass ? Settings.ShakeClass : TSubclassOf<UCameraShakeBase>(UChronosCameraShake::StaticClass());
	PlayerController->PlayerCameraManager->StartCameraShake(ShakeClass, Settings.Scale);
}

void UChronosFeedbackComponent::PlayImpactSound(USoundBase* Sound, const FVector& Location) const
{
	if (Sound)
	{
		const float Pitch = GetWorldTimeScale() < 1.0f ? ChronosImpactPitch : 1.0f;
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, 1.0f, Pitch);
	}
}

void UChronosFeedbackComponent::SpawnImpactEffect(UNiagaraSystem* Effect, const FVector& Location) const
{
	if (!Effect)
	{
		return;
	}
	// O efeito solto nao pertence a um ator dilatado: recebe o fator do Chronos direto.
	if (UNiagaraComponent* Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Location))
	{
		Component->SetCustomTimeDilation(GetWorldTimeScale());
	}
}

float UChronosFeedbackComponent::GetWorldTimeScale() const
{
	const UChronosComponent* Chronos = GetOwner()->FindComponentByClass<UChronosComponent>();
	return Chronos ? Chronos->GetChronosTimeScale() : 1.0f;
}
