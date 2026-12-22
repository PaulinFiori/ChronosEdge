#include "Feedback/ChronosFeedbackComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Character/GrappleComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Engine/World.h"
#include "Feedback/ChronosAfterimage.h"
#include "Feedback/ChronosCameraShake.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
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
		Combat->OnPlayerDied.AddUniqueDynamic(this, &UChronosFeedbackComponent::HandlePlayerDied);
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

void UChronosFeedbackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Fim de nivel ja leva os rastros junto com o mundo.
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		ClearAfterimages();
	}
	Super::EndPlay(EndPlayReason);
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
		HighlightPerfectDodge();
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
		// A esquiva avisa antes de o dash andar: a malha ainda esta na origem.
		SpawnDodgeAfterimage();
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

void UChronosFeedbackComponent::HandlePlayerDied()
{
	ClearAfterimages();
}

void UChronosFeedbackComponent::SpawnDodgeAfterimage()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character)
	{
		return;
	}
	Afterimages.RemoveAll([](const TWeakObjectPtr<AChronosAfterimage>& Ghost) { return !Ghost.IsValid(); });

	AChronosAfterimage* Ghost = AChronosAfterimage::Spawn(
		Character->GetMesh(), AfterimageMaterial, AfterimageColor, AfterimageDuration);
	if (Ghost)
	{
		Afterimages.Add(Ghost);
	}
	if (!Character->GetCharacterMovement()->IsFalling())
	{
		DodgeOriginAfterimage = Ghost;
	}
}

void UChronosFeedbackComponent::HighlightPerfectDodge()
{
	AChronosAfterimage* Ghost = DodgeOriginAfterimage.Get();
	if (!Ghost)
	{
		return;
	}
	// Varios golpes na mesma janela nao repetem o destaque.
	DodgeOriginAfterimage.Reset();

	Ghost->Restart(PerfectAfterimageColor, PerfectAfterimageDuration, 0.0f);
	if (AChronosAfterimage* Pulse = Ghost->SpawnPulse(PerfectAfterimageColor, PerfectAfterimageDuration, PerfectPulseGrowth))
	{
		Afterimages.Add(Pulse);
	}
}

void UChronosFeedbackComponent::ClearAfterimages()
{
	for (const TWeakObjectPtr<AChronosAfterimage>& Ghost : Afterimages)
	{
		if (Ghost.IsValid())
		{
			Ghost->Destroy();
		}
	}
	Afterimages.Reset();
	DodgeOriginAfterimage.Reset();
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
