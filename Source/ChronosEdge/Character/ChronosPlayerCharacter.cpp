#include "Character/ChronosPlayerCharacter.h"

#include "Blueprint/UserWidget.h"
#include "Character/ChronosLockOnComponent.h"
#include "Character/GrappleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "Combat/ChronosCrystalComponent.h"
#include "Combat/ChronosWeaponComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Feedback/ChronosFeedbackComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "UI/ChronosDeathScreenWidget.h"
#include "UI/ChronosHUDWidget.h"
#include "UI/ChronosPauseMenuWidget.h"

AChronosPlayerCharacter::AChronosPlayerCharacter()
{
	ChronosComponent = CreateDefaultSubobject<UChronosComponent>(TEXT("Chronos"));
	CombatComponent = CreateDefaultSubobject<UChronosCombatComponent>(TEXT("Combat"));
	CrystalComponent = CreateDefaultSubobject<UChronosCrystalComponent>(TEXT("Crystals"));
	LockOnComponent = CreateDefaultSubobject<UChronosLockOnComponent>(TEXT("LockOn"));
	FeedbackComponent = CreateDefaultSubobject<UChronosFeedbackComponent>(TEXT("Feedback"));
	WeaponComponent = CreateDefaultSubobject<UChronosWeaponComponent>(TEXT("Weapons"));

	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	// O padrao da engine (40) deixaria a capsula muito menor que o personagem.
	GetCharacterMovement()->SetCrouchedHalfHeight(60.0f);
}

void AChronosPlayerCharacter::CreateTestInput()
{
	if (TestMappingContext)
	{
		return;
	}

	ToggleChronosAction = NewObject<UInputAction>(this);
	TestMappingContext = NewObject<UInputMappingContext>(this);
	TestMappingContext->MapKey(ToggleChronosAction, EKeys::E);

	LightAttackAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(LightAttackAction, EKeys::LeftMouseButton);
	HeavyAttackAction = NewObject<UInputAction>(this);
	for (const FKey& Key : HeavyAttackKeys)
	{
		TestMappingContext->MapKey(HeavyAttackAction, Key);
	}
	ParryAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(ParryAction, EKeys::F);
	DodgeAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(DodgeAction, EKeys::LeftShift);
	SwapWeaponAction = NewObject<UInputAction>(this);
	for (const FKey& Key : SwapWeaponKeys)
	{
		TestMappingContext->MapKey(SwapWeaponAction, Key);
	}
	CrouchAction = NewObject<UInputAction>(this);
	for (const FKey& Key : CrouchKeys)
	{
		TestMappingContext->MapKey(CrouchAction, Key);
	}
	LockOnAction = NewObject<UInputAction>(this);
	for (const FKey& Key : LockOnKeys)
	{
		TestMappingContext->MapKey(LockOnAction, Key);
	}
	NextTargetAction = NewObject<UInputAction>(this);
	for (const FKey& Key : NextTargetKeys)
	{
		TestMappingContext->MapKey(NextTargetAction, Key);
	}
	PreviousTargetAction = NewObject<UInputAction>(this);
	for (const FKey& Key : PreviousTargetKeys)
	{
		TestMappingContext->MapKey(PreviousTargetAction, Key);
	}
	PauseAction = NewObject<UInputAction>(this);
	PauseAction->bTriggerWhenPaused = true; // senao o jogo nao sai da pausa
	for (const FKey& Key : PauseKeys)
	{
		TestMappingContext->MapKey(PauseAction, Key);
	}

	RestartAction = NewObject<UInputAction>(this);
	for (const FKey& Key : RestartKeys)
	{
		TestMappingContext->MapKey(RestartAction, Key);
	}

#if !UE_BUILD_SHIPPING
	DebugFillChronosAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(DebugFillChronosAction, EKeys::K);
#endif
}

void AChronosPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	CreateTestInput();
	EnhancedInput->BindAction(ToggleChronosAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::ToggleChronosInput);
	EnhancedInput->BindAction(LightAttackAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::PressAttack);
	EnhancedInput->BindAction(LightAttackAction, ETriggerEvent::Completed, this, &AChronosPlayerCharacter::ReleaseAttack);
	EnhancedInput->BindAction(HeavyAttackAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::HeavyAttackInput);
	EnhancedInput->BindAction(ParryAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::ParryInput);
	EnhancedInput->BindAction(DodgeAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::DodgeInput);
	EnhancedInput->BindAction(SwapWeaponAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::SwapWeaponInput);
	EnhancedInput->BindAction(CrouchAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::StartCrouch);
	EnhancedInput->BindAction(CrouchAction, ETriggerEvent::Completed, this, &AChronosPlayerCharacter::StopCrouch);
	EnhancedInput->BindAction(LockOnAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::LockOnInput);
	EnhancedInput->BindAction(NextTargetAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::NextTargetInput);
	EnhancedInput->BindAction(PreviousTargetAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::PreviousTargetInput);
	EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::TogglePause);
	EnhancedInput->BindAction(RestartAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::RestartInput);

	if (DebugFillChronosAction)
	{
		EnhancedInput->BindAction(DebugFillChronosAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::DebugFillChronosInput);
	}
}

void AChronosPlayerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
	{
		CreateTestInput();
		InputSubsystem->AddMappingContext(TestMappingContext, 1);
	}

	// Possuido depois do BeginPlay (spawn com o jogo ja rodando).
	if (HasActorBegunPlay())
	{
		CreateWidgets();
	}
}

void AChronosPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	// Lido aqui porque o Blueprint define a velocidade andando.
	GetCharacterMovement()->MaxWalkSpeedCrouched = GetCharacterMovement()->MaxWalkSpeed * CrouchSpeedScale;
	if (UGrappleComponent* Grapple = FindComponentByClass<UGrappleComponent>())
	{
		Grapple->OnCooldownStarted.AddUniqueDynamic(this, &AChronosPlayerCharacter::HandleGrappleUsed);
	}
	// O SpringArm vem do Blueprint filho; soma ao que ele ja definir.
	if (USpringArmComponent* Arm = FindComponentByClass<USpringArmComponent>())
	{
		Arm->SocketOffset += CameraShoulderOffset;
	}
	CreateWidgets();
}

void AChronosPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (UUserWidget* Widget : { static_cast<UUserWidget*>(HUDWidget), static_cast<UUserWidget*>(PauseMenuWidget),
		static_cast<UUserWidget*>(DeathScreenWidget) })
	{
		if (Widget)
		{
			Widget->RemoveFromParent();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AChronosPlayerCharacter::CreateWidgets()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->IsLocalPlayerController() || !PlayerController->GetLocalPlayer())
	{
		return;
	}

	if (!HUDWidget && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UChronosHUDWidget>(PlayerController, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport(0);
			HUDWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
			// O gancho vem do Blueprint filho, por isso a busca.
			HUDWidget->BindToPlayer(CombatComponent, ChronosComponent, FindComponentByClass<UGrappleComponent>());
			HUDWidget->SetWeaponSource(WeaponComponent);
		}
	}

	if (!DeathScreenWidget && DeathScreenWidgetClass)
	{
		DeathScreenWidget = CreateWidget<UChronosDeathScreenWidget>(PlayerController, DeathScreenWidgetClass);
		if (DeathScreenWidget)
		{
			DeathScreenWidget->AddToViewport(10);
			DeathScreenWidget->BindToPlayer(this);
		}
	}

	if (!PauseMenuWidget && PauseMenuWidgetClass)
	{
		PauseMenuWidget = CreateWidget<UChronosPauseMenuWidget>(PlayerController, PauseMenuWidgetClass);
		if (PauseMenuWidget)
		{
			PauseMenuWidget->AddToViewport(20);
			PauseMenuWidget->BindToPlayer(this);
		}
	}
}

void AChronosPlayerCharacter::SetMenuInput(bool bMenu)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}

	PlayerController->SetShowMouseCursor(bMenu);
	if (bMenu)
	{
		// GameAndUI: as teclas (P, R) continuam chegando ao jogo.
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PlayerController->SetInputMode(InputMode);
	}
	else
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
}

void AChronosPlayerCharacter::ToggleChronosInput()
{
	ChronosComponent->ToggleChronos();
}

void AChronosPlayerCharacter::DebugFillChronosInput()
{
	ChronosComponent->AddChronos(50.0f);
}

void AChronosPlayerCharacter::StartCrouch()
{
	if (!CombatComponent->IsDead())
	{
		Crouch();
	}
}

void AChronosPlayerCharacter::StopCrouch()
{
	UnCrouch();
}

void AChronosPlayerCharacter::Jump()
{
	if (GetCharacterMovement()->bWantsToCrouch || IsCrouched())
	{
		// Na hora: o pulo e recusado enquanto a capsula esta agachada.
		UnCrouch();
		GetCharacterMovement()->UnCrouch();
	}
	Super::Jump();
}

void AChronosPlayerCharacter::HandleGrappleUsed(float Cooldown)
{
	StopCrouch();
}

void AChronosPlayerCharacter::PressAttack()
{
	StopCrouch();
	GetWorldTimerManager().SetTimer(AttackChargeTimer, this, &AChronosPlayerCharacter::ReleaseChargedAttack, HeavyHoldTime, false);
}

void AChronosPlayerCharacter::ReleaseAttack()
{
	if (GetWorldTimerManager().IsTimerActive(AttackChargeTimer))
	{
		CancelAttackCharge();
		CombatComponent->LightAttack();
	}
}

void AChronosPlayerCharacter::CancelAttackCharge()
{
	GetWorldTimerManager().ClearTimer(AttackChargeTimer);
}

void AChronosPlayerCharacter::ReleaseChargedAttack()
{
	// Sem Stamina a carga continua pendente, e soltar o botao da o golpe leve.
	// Com o swing anterior em andamento, tenta de novo logo em seguida.
	if (!CombatComponent->IsSwingReady() || CombatComponent->GetStamina() < CombatComponent->HeavyAttackStaminaCost)
	{
		GetWorldTimerManager().SetTimer(AttackChargeTimer, this, &AChronosPlayerCharacter::ReleaseChargedAttack, 0.02f, false);
		return;
	}
	CancelAttackCharge();
	CombatComponent->HeavyAttack();
}

void AChronosPlayerCharacter::HeavyAttackInput()
{
	CombatComponent->HeavyAttack();
}

void AChronosPlayerCharacter::ParryInput()
{
	CancelAttackCharge();
	CombatComponent->StartParry();
}

void AChronosPlayerCharacter::DodgeInput()
{
	CancelAttackCharge();
	StopCrouch();
	CombatComponent->Dodge();
}

void AChronosPlayerCharacter::SwapWeaponInput()
{
	WeaponComponent->SwapWeapon();
}

void AChronosPlayerCharacter::LockOnInput()
{
	LockOnComponent->ToggleLockOn();
}

void AChronosPlayerCharacter::NextTargetInput()
{
	LockOnComponent->SwitchTarget(true);
}

void AChronosPlayerCharacter::PreviousTargetInput()
{
	LockOnComponent->SwitchTarget(false);
}

void AChronosPlayerCharacter::TogglePause()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}

	const bool bPause = !PlayerController->IsPaused();
	if (!PlayerController->SetPause(bPause))
	{
		return; // o GameMode recusou
	}

	// A soltura pode se perder na pausa.
	CancelAttackCharge();
	StopCrouch();

	// Saindo da pausa morto, o cursor fica para o botao da tela de morte.
	SetMenuInput(bPause || (DeathScreenWidget && CombatComponent->IsDead()));
	OnPauseToggled.Broadcast(bPause);
}

void AChronosPlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	CombatComponent->OnPlayerDied.AddUniqueDynamic(this, &AChronosPlayerCharacter::HandlePlayerDied);
	CombatComponent->OnFeedbackCue.AddUniqueDynamic(this, &AChronosPlayerCharacter::HandleCombatCue);
}

void AChronosPlayerCharacter::HandleCombatCue(EChronosFeedbackCue Cue, FVector Location)
{
	if (Cue == EChronosFeedbackCue::Dodge && DodgeMontage)
	{
		PlayAnimMontage(DodgeMontage);
	}
}

void AChronosPlayerCharacter::HandlePlayerDied()
{
	CancelAttackCharge();
	LockOnComponent->Unlock();
	ChronosComponent->DeactivateChronos();
	StopJumping();
	StopCrouch();
	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}

	// A queda continua se morrer no ar; so o movimento horizontal, o comando e a camera param.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->Velocity = FVector(0.0f, 0.0f, Movement->Velocity.Z);
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetIgnoreMoveInput(true);
		// Depois do Unlock, que devolve o bloqueio do lock-on (o PlayerController conta os pedidos).
		PlayerController->SetIgnoreLookInput(true);
	}

	if (DeathScreenWidget)
	{
		SetMenuInput(true);
	}
}

bool AChronosPlayerCharacter::CanJumpInternal_Implementation() const
{
	return !CombatComponent->IsDead() && Super::CanJumpInternal_Implementation();
}

void AChronosPlayerCharacter::RestartInput()
{
	RestartArena();
}

bool AChronosPlayerCharacter::RestartArena()
{
	if (!CombatComponent->IsDead())
	{
		return false;
	}

	ReloadArena();
	return true;
}

void AChronosPlayerCharacter::ReloadArena()
{
	// O modo de input fica no viewport e passaria para o nivel recarregado.
	SetMenuInput(false);

	// Devolve os bloqueios da morte, caso o PlayerController sobreviva a recarga (seamless travel).
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController && CombatComponent->IsDead())
	{
		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
	}

	// Nome completo do pacote, sem o prefixo que o PIE acrescenta.
	const FString Level = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	UGameplayStatics::OpenLevel(this, FName(*Level));
}

void AChronosPlayerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	CombatComponent->ResetAirDash();
}
