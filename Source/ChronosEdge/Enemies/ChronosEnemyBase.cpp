#include "Enemies/ChronosEnemyBase.h"

#include "Chronos/ChronosTimeSubsystem.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosCombatFeedbackSubsystem.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/MeshComponent.h"
#include "Components/WidgetComponent.h"
#include "DrawDebugHelpers.h"
#include "Enemies/ChronosEnemyAIController.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "UI/ChronosDebugHUD.h"
#include "UI/ChronosEnemyOverheadWidget.h"
#include "Character/ChronosLockOnComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FName EnemyTag(TEXT("Enemy"));

	/** Trecho final da telegrafia desenhado em vermelho. */
	constexpr float TelegraphWarningTime = 0.2f;
	constexpr float TimerTolerance = 1.e-4f;

	/** Altura do widget acima do centro da capsula e meia largura testada contra oclusao, em cm. */
	constexpr float OverheadHeight = 150.0f;
	constexpr float OverheadHalfWidth = 40.0f;

	/** Passo (cm) ao procurar, de volta ate o inimigo, um destino de puxao com NavMesh. */
	constexpr float PullSearchStep = 50.0f;
	/** Folga acima do chao, para a capsula nao raspar durante o puxao. */
	constexpr float PullFloorClearance = 5.0f;
}

AChronosEnemyBase::AChronosEnemyBase()
{
	Tags.Add(EnemyTag);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FlashMaterial(
		TEXT("/Game/ChronosEdge/Materials/M_ChronosHitFlash"));
	HitFlashMaterial = FlashMaterial.Object;

	static ConstructorHelpers::FClassFinder<UChronosEnemyOverheadWidget> OverheadClass(
		TEXT("/Game/ChronosEdge/UI/WBP_EnemyOverhead"));

	OverheadComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("Overhead"));
	OverheadComponent->SetupAttachment(GetCapsuleComponent());
	OverheadComponent->SetRelativeLocation(FVector(0.0f, 0.0f, OverheadHeight));
	OverheadComponent->SetWidgetSpace(EWidgetSpace::Screen);
	OverheadComponent->SetDrawAtDesiredSize(true);
	OverheadComponent->SetPivot(FVector2D(0.5f, 1.0f));
	OverheadComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OverheadComponent->SetCanEverAffectNavigation(false);
	if (OverheadClass.Succeeded())
	{
		OverheadComponent->SetWidgetClass(OverheadClass.Class);
	}

	WeaponComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Weapon"));
	WeaponComponent->SetupAttachment(GetMesh());
	WeaponComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponComponent->SetCanEverAffectNavigation(false);

	DisplayName = FText::FromString(TEXT("Espadachim"));

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AChronosEnemyAIController::StaticClass();

	// O inimigo olha para a direcao em que anda, em vez de girar junto com o controller.
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
}

void AChronosEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	if (UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>())
	{
		TimeSubsystem->RegisterActor(this);
	}

	UpdateOverhead();
}

void AChronosEnemyBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>())
	{
		TimeSubsystem->UnregisterActor(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AChronosEnemyBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Antes do BeginPlay nao ha o que reaplicar: o registro cobre o controller.
	UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>();
	if (TimeSubsystem && HasActorBegunPlay())
	{
		TimeSubsystem->RegisterActor(this);
	}
}

void AChronosEnemyBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// So com malha: Atirador e Drone nao tem, e procurar o socket neles so gera aviso no log.
	static const FName HandSocket(TEXT("HandGrip_R"));
	if (GetMesh()->GetSkeletalMeshAsset() && GetMesh()->DoesSocketExist(HandSocket))
	{
		WeaponComponent->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, HandSocket);
	}
}

void AChronosEnemyBase::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	CurrentHealth = MaxHealth;
	CurrentPosture = MaxPosture;
}

void AChronosEnemyBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		// Corpo no chao: o tempo dele segue a escala do inimigo, como a animacao.
		if (CorpseRemaining > 0.0f)
		{
			CustomTimeDilation = GetChronosScale();
			CorpseRemaining -= GetWorld()->GetDeltaSeconds() * GetChronosScale();
			if (CorpseRemaining <= 0.0f)
			{
				Destroy();
			}
		}
		return;
	}

	UpdateFeedback();
	UpdateOverhead();
	if (HitstopEndTime > 0.0)
	{
		return; // congelado
	}

	// Delta do mundo x fator do subsistema, como na patrulha: DeltaSeconds ja vem dilatado.
	const float ScaledDelta = GetWorld()->GetDeltaSeconds() * GetChronosScale();

	if (IsStaggered())
	{
		StaggerRemaining -= ScaledDelta;
		if (StaggerRemaining <= TimerTolerance)
		{
			StaggerRemaining = 0.0f;
			// So a postura quebrada volta cheia: um stagger vindo de outra causa nao a restaura.
			if (CurrentPosture <= 0.0f)
			{
				CurrentPosture = MaxPosture;
			}
		}
		if (!IsInterrupted())
		{
			return;
		}
	}

	// O puxao anda mesmo durante o Stagger de postura.
	if (bPulled)
	{
		UpdatePull(ScaledDelta);
		return;
	}
	if (PullStunRemaining > 0.0f)
	{
		PullStunRemaining = FMath::Max(0.0f, PullStunRemaining - ScaledDelta);
		return;
	}
	if (IsStaggered())
	{
		return;
	}

	if (IsAttacking())
	{
		TelegraphRemaining -= ScaledDelta;
		if (TelegraphRemaining <= TimerTolerance)
		{
			TelegraphRemaining = 0.0f;
			AttackCooldownRemaining = AttackInterval;
			ResolveAttack(AttackTarget.Get());
			return;
		}

#if ENABLE_DRAW_DEBUG
		// Esfera que encolhe ate o golpe.
		const float Alpha = TelegraphDuration > 0.0f ? TelegraphRemaining / TelegraphDuration : 0.0f;
		DrawDebugSphere(GetWorld(), GetActorLocation(), 60.0f + 80.0f * Alpha, 16,
			TelegraphRemaining <= TelegraphWarningTime ? FColor::Red : FColor::Yellow);
#endif
		return;
	}

	AttackCooldownRemaining = FMath::Max(0.0f, AttackCooldownRemaining - ScaledDelta);
	UpdateLocomotion(ScaledDelta);

	if (bAutoAttack && AttackCooldownRemaining <= 0.0f)
	{
		const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
		APawn* Player = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (Player && FVector::Dist(GetActorLocation(), Player->GetActorLocation()) <= AttackRange)
		{
			StartTestAttack(Player);
		}
	}
}

bool AChronosEnemyBase::ApplyDamage(float Damage)
{
	if (IsDead() || Damage <= 0.0f)
	{
		return false;
	}

	const float Dealt = FMath::Min(Damage, CurrentHealth);
	CurrentHealth -= Dealt;
	UChronosCombatFeedbackSubsystem::Show(*this, EChronosFloatingText::Damage,
		FString::Printf(TEXT("-%d"), FMath::RoundToInt(Dealt)));
	StartHitFlash();
	if (!IsDead())
	{
		PlayHitReact();
		return false;
	}

	TelegraphRemaining = 0.0f;
	StaggerRemaining = 0.0f;
	PullStunRemaining = 0.0f;
	bPulled = false;
	// O hitstop do golpe fatal nao pode congelar o que sobrar do inimigo: o Tick morto nao o encerra.
	HitstopEndTime = 0.0;
	CustomTimeDilation = GetChronosScale();
	// O Tick morto nao apaga o flash.
	StopHitFlash();
	HandleDeath();
	return true;
}

void AChronosEnemyBase::HandleDeath()
{
	if (CorpseDuration <= 0.0f || !PlayMontage(DeathMontage))
	{
		Destroy();
		return;
	}

	CorpseRemaining = CorpseDuration;
	// O corpo nao bloqueia, nao anda e nao tem mais barras.
	StopMoving();
	DetachFromControllerPendingDestroy();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OverheadComponent->SetVisibility(false);
}

bool AChronosEnemyBase::PlayMontage(UAnimMontage* Montage, float PlayRate)
{
	return Montage && PlayAnimMontage(Montage, PlayRate) > 0.0f;
}

void AChronosEnemyBase::PlayHitReact()
{
	// Atacando ou atordoado, a animacao em curso e o aviso: o flash basta.
	if (!IsStaggered() && !IsAttacking())
	{
		PlayMontage(HitReactMontage);
	}
}

bool AChronosEnemyBase::ApplyPostureDamage(float Damage)
{
	if (IsDead() || IsStaggered() || Damage <= 0.0f)
	{
		return false;
	}

	const float Dealt = FMath::Min(Damage, CurrentPosture);
	CurrentPosture -= Dealt;
	UChronosCombatFeedbackSubsystem::Show(*this, EChronosFloatingText::Posture,
		FString::Printf(TEXT("-%d"), FMath::RoundToInt(Dealt)));
	StartHitFlash();
	if (CurrentPosture > 0.0f)
	{
		PlayHitReact();
		return false;
	}

	ApplyStagger(StaggerDuration);
	if (StaggerRemaining <= 0.0f)
	{
		CurrentPosture = MaxPosture;
	}
	return true;
}

void AChronosEnemyBase::ApplyStagger(float Duration)
{
	UChronosCombatFeedbackSubsystem::Show(*this, EChronosFloatingText::Stagger, TEXT("STAGGER"));
	StaggerRemaining = FMath::Max(StaggerRemaining, Duration);
	TelegraphRemaining = 0.0f;
	AttackCooldownRemaining = AttackInterval;
	StopMoving();

	if (StaggerMontage && Duration > 0.0f)
	{
		PlayMontage(StaggerMontage, StaggerMontage->GetPlayLength() / Duration);
	}
	else if (AttackMontage)
	{
		StopAnimMontage(AttackMontage);
	}
}

bool AChronosEnemyBase::StartTestAttack(AActor* Target)
{
	if (!IsValid(Target) || IsDead() || IsStaggered() || IsInterrupted() || IsAttacking())
	{
		return false;
	}

	AttackTarget = Target;
	TelegraphRemaining = FMath::Max(TelegraphDuration, UE_KINDA_SMALL_NUMBER);
	StopMoving();

	FaceTarget(*Target);
	PlayMontage(AttackMontage, TelegraphDuration > 0.0f ? AttackImpactTime / TelegraphDuration : 1.0f);
	return true;
}

bool AChronosEnemyBase::StartPull(const AActor* Puller, float StopDistance, float Speed, float StunDuration)
{
	if (!IsValid(Puller) || IsDead() || Speed <= 0.0f)
	{
		return false;
	}

	FVector Away = (GetActorLocation() - Puller->GetActorLocation()).GetSafeNormal2D();
	if (Away.IsNearlyZero())
	{
		Away = Puller->GetActorForwardVector();
	}
	FVector Destination;
	if (!FindPullDestination(*Puller, Puller->GetActorLocation() + Away * StopDistance, Destination))
	{
		return false;
	}

	TelegraphRemaining = 0.0f;
	StopMoving();
	FaceTarget(*Puller);
	if (AttackMontage)
	{
		StopAnimMontage(AttackMontage);
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!bPulled)
	{
		bRestoreNoMovement = Movement->MovementMode == MOVE_None;
	}
	// Voando: sem gravidade nem chao no caminho, so este componente move o inimigo.
	Movement->SetMovementMode(MOVE_Flying);

	PullDestination = Destination;
	PullSpeed = Speed;
	PullStunRemaining = FMath::Max(0.0f, StunDuration);
	bPulled = true;
	return true;
}

bool AChronosEnemyBase::CanBePulledFrom(const AActor& Puller, float StopDistance, float MinTravel) const
{
	return FVector::Dist2D(Puller.GetActorLocation(), GetActorLocation()) > StopDistance + MinTravel;
}

bool AChronosEnemyBase::FindPullDestination(const AActor& Puller, const FVector& Desired, FVector& OutDestination) const
{
	const UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSystem || !NavSystem->GetDefaultNavDataInstance())
	{
		OutDestination = FVector(Desired.X, Desired.Y, GetActorLocation().Z);
		return true;
	}

	// Ponto sem NavMesh (beirada, abismo): recua em direcao ao inimigo ate achar chao.
	const FVector Back(GetActorLocation().X - Desired.X, GetActorLocation().Y - Desired.Y, 0.0f);
	const float Length = Back.Size();
	const FVector Extent(PullSearchStep, PullSearchStep, 500.0f);
	for (float Distance = 0.0f; Distance < Length; Distance += PullSearchStep)
	{
		FNavLocation Location;
		if (NavSystem->ProjectPointToNavigation(Desired + Back.GetSafeNormal() * Distance, Location, Extent))
		{
			OutDestination = Location.Location
				+ FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + PullFloorClearance);
			return true;
		}
	}
	return false;
}

void AChronosEnemyBase::UpdatePull(float ScaledDelta)
{
	const FVector ToDestination = PullDestination - GetActorLocation();
	const float Step = PullSpeed * ScaledDelta;
	const bool bArrives = Step >= ToDestination.Size();
	const FVector Delta = bArrives ? ToDestination : ToDestination.GetSafeNormal() * Step;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	FHitResult Hit;
	Movement->SafeMoveUpdatedComponent(Delta, GetActorQuat(), true, Hit);
	bool bBlocked = false;
	if (Hit.IsValidBlockingHit())
	{
		// Chao e rampa: desliza. Parede ou outro inimigo: para ali.
		bBlocked = !Movement->IsWalkable(Hit);
		if (!bBlocked)
		{
			// Publico so na classe base.
			UMovementComponent* Slider = Movement;
			Slider->SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
		}
	}

	if (bArrives || bBlocked)
	{
		EndPull();
	}
}

void AChronosEnemyBase::EndPull()
{
	bPulled = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();
	Movement->SetMovementMode(bRestoreNoMovement ? MOVE_None : GetPullExitMovementMode());
	OnPullFinished();
}

void AChronosEnemyBase::FaceTarget(const AActor& Target)
{
	const FVector ToTarget = Target.GetActorLocation() - GetActorLocation();
	SetActorRotation(FRotator(0.0f, ToTarget.Rotation().Yaw, 0.0f));
}

bool AChronosEnemyBase::GetEngagementDestination(const AActor& Target, FVector& OutDestination)
{
	if (FVector::Dist(GetActorLocation(), Target.GetActorLocation()) <= AttackRange)
	{
		return false;
	}
	OutDestination = Target.GetActorLocation();
	return true;
}

void AChronosEnemyBase::StopMoving()
{
	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
}

void AChronosEnemyBase::ResolveAttack(AActor* Target)
{
	UChronosCombatComponent* Combat = Target ? Target->FindComponentByClass<UChronosCombatComponent>() : nullptr;
	if (!Combat)
	{
		return;
	}

	FVector Afterimage;
	const bool bInRange = FVector::Dist(GetActorLocation(), Target->GetActorLocation()) <= AttackRange
		|| (Combat->GetDodgeAfterimage(Afterimage) && FVector::Dist(GetActorLocation(), Afterimage) <= AttackRange);
	if (bInRange) // fora disso, o alvo saiu do alcance durante a telegrafia
	{
		Combat->ReceiveHit(AttackDamage, this);
	}
}

void AChronosEnemyBase::ApplyHitstop(float Duration)
{
	if (Duration <= 0.0f || IsDead())
	{
		return;
	}

	HitstopEndTime = FMath::Max(HitstopEndTime, GetWorld()->GetTimeSeconds() + Duration);
	CustomTimeDilation = HitstopTimeDilation;
}

void AChronosEnemyBase::StartHitFlash()
{
	if (HitFlashDuration <= 0.0f)
	{
		return;
	}

	if (!HitFlashInstance && HitFlashMaterial)
	{
		HitFlashInstance = UMaterialInstanceDynamic::Create(HitFlashMaterial, this);
	}

	HitFlashEndTime = GetWorld()->GetTimeSeconds() + HitFlashDuration;
	if (HitFlashInstance)
	{
		HitFlashInstance->SetVectorParameterValue(TEXT("HitFlashColor"), HitFlashColor);
		// O widget sobre a cabeca tambem e um UMeshComponent, mas nao faz parte do corpo.
		for (UMeshComponent* Mesh : TInlineComponentArray<UMeshComponent*>(this))
		{
			if (Mesh != OverheadComponent)
			{
				Mesh->SetOverlayMaterial(HitFlashInstance);
			}
		}
	}
	SetHitFlashAmount(1.0f);
}

void AChronosEnemyBase::StopHitFlash()
{
	HitFlashEndTime = 0.0;
	SetHitFlashAmount(0.0f);
	for (UMeshComponent* Mesh : TInlineComponentArray<UMeshComponent*>(this))
	{
		if (HitFlashInstance && Mesh->GetOverlayMaterial() == HitFlashInstance)
		{
			Mesh->SetOverlayMaterial(nullptr);
		}
	}
}

void AChronosEnemyBase::SetHitFlashAmount(float Amount)
{
	HitFlashAmount = Amount;
	if (HitFlashInstance)
	{
		HitFlashInstance->SetScalarParameterValue(TEXT("HitFlashAmount"), Amount);
	}
}

bool AChronosEnemyBase::IsHitFlashing() const
{
	return HitFlashAmount > 0.0f;
}

void AChronosEnemyBase::UpdateFeedback()
{
	// Tempo do mundo: flash e hitstop nao esticam com o Chronos.
	const double Now = GetWorld()->GetTimeSeconds() + TimerTolerance;

	if (HitFlashEndTime > 0.0)
	{
		if (Now >= HitFlashEndTime)
		{
			StopHitFlash();
		}
		else
		{
			// Cheio na primeira metade, depois apaga.
			SetHitFlashAmount(FMath::Min(1.0f, static_cast<float>(HitFlashEndTime - Now) / (0.5f * HitFlashDuration)));
		}
	}

	if (HitstopEndTime > 0.0 && Now >= HitstopEndTime)
	{
		HitstopEndTime = 0.0;
		CustomTimeDilation = GetChronosScale();
	}
}

UChronosEnemyOverheadWidget* AChronosEnemyBase::GetOverheadWidget() const
{
	return Cast<UChronosEnemyOverheadWidget>(OverheadComponent->GetWidget());
}

bool AChronosEnemyBase::IsAttackImminent() const
{
	return IsAttacking() && TelegraphRemaining <= TelegraphWarningTime;
}

bool AChronosEnemyBase::ShouldShowOverhead(const FVector& ViewLocation, const FRotator& ViewRotation,
	const ACharacter* Player) const
{
	if (IsDead() || (Player && FVector::Dist(GetActorLocation(), Player->GetActorLocation()) > OverheadMaxDistance))
	{
		return false;
	}

	const FVector Anchor = OverheadComponent->GetComponentLocation();
	if (FVector::DotProduct(ViewRotation.Vector(), Anchor - ViewLocation) <= 0.0f)
	{
		return false; // atras da camera
	}

	// Screen space desenha por cima de tudo: testa o centro e as pontas, como a HUD de debug fazia.
	const FVector Side = FRotationMatrix(ViewRotation).GetUnitAxis(EAxis::Y) * OverheadHalfWidth;
	for (const FVector& Point : { Anchor - Side, Anchor, Anchor + Side })
	{
		if (AChronosDebugHUD::IsViewBlocked(*GetWorld(), ViewLocation, Point, this, Player))
		{
			return false;
		}
	}
	return true;
}

void AChronosEnemyBase::UpdateOverhead()
{
	UChronosEnemyOverheadWidget* Widget = GetOverheadWidget();
	if (!Widget)
	{
		return;
	}

	// O jogador pode nascer depois do inimigo: procura o lock-on ate achar.
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PlayerController ? PlayerController->GetPawn() : nullptr;
	Widget->BindToEnemy(this, Player ? Player->FindComponentByClass<UChronosLockOnComponent>() : nullptr);
	Widget->RefreshValues();

	if (PlayerController)
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
		OverheadComponent->SetVisibility(ShouldShowOverhead(ViewLocation, ViewRotation, Cast<ACharacter>(Player)));
	}
}

float AChronosEnemyBase::GetChronosScale() const
{
	const UChronosTimeSubsystem* TimeSubsystem = GetWorld()->GetSubsystem<UChronosTimeSubsystem>();
	return TimeSubsystem ? TimeSubsystem->GetTimeScaleFor(this) : 1.0f;
}
