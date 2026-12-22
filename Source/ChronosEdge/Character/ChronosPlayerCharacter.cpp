#include "Character/ChronosPlayerCharacter.h"

#include "Character/ChronosLockOnComponent.h"
#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"

AChronosPlayerCharacter::AChronosPlayerCharacter()
{
	ChronosComponent = CreateDefaultSubobject<UChronosComponent>(TEXT("Chronos"));
	CombatComponent = CreateDefaultSubobject<UChronosCombatComponent>(TEXT("Combat"));
	LockOnComponent = CreateDefaultSubobject<UChronosLockOnComponent>(TEXT("LockOn"));
}

void AChronosPlayerCharacter::CreateTestInput()
{
	if (TestMappingContext)
	{
		return;
	}

	ToggleChronosAction = NewObject<UInputAction>(this);
	TestMappingContext = NewObject<UInputMappingContext>(this);
	TestMappingContext->MapKey(ToggleChronosAction, EKeys::Q);

	LightAttackAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(LightAttackAction, EKeys::LeftMouseButton);
	ParryAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(ParryAction, EKeys::F);
	DodgeAction = NewObject<UInputAction>(this);
	TestMappingContext->MapKey(DodgeAction, EKeys::LeftShift);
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
	EnhancedInput->BindAction(LightAttackAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::LightAttackInput);
	EnhancedInput->BindAction(ParryAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::ParryInput);
	EnhancedInput->BindAction(DodgeAction, ETriggerEvent::Started, this, &AChronosPlayerCharacter::DodgeInput);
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
}

void AChronosPlayerCharacter::ToggleChronosInput()
{
	ChronosComponent->ToggleChronos();
}

void AChronosPlayerCharacter::DebugFillChronosInput()
{
	ChronosComponent->AddChronos(50.0f);
}

void AChronosPlayerCharacter::LightAttackInput()
{
	CombatComponent->LightAttack();
}

void AChronosPlayerCharacter::ParryInput()
{
	CombatComponent->StartParry();
}

void AChronosPlayerCharacter::DodgeInput()
{
	CombatComponent->Dodge();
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

	PlayerController->SetShowMouseCursor(bPause);
	if (bPause)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PlayerController->SetInputMode(InputMode);
	}
	else
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
	OnPauseToggled.Broadcast(bPause);
}

void AChronosPlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	CombatComponent->OnPlayerDied.AddUniqueDynamic(this, &AChronosPlayerCharacter::HandlePlayerDied);
}

void AChronosPlayerCharacter::HandlePlayerDied()
{
	LockOnComponent->Unlock();
	ChronosComponent->DeactivateChronos();
	StopJumping();

	// A queda continua se morrer no ar; so o movimento horizontal e o comando param.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->Velocity = FVector(0.0f, 0.0f, Movement->Velocity.Z);
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetIgnoreMoveInput(true);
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

	// Nome completo do pacote, sem o prefixo que o PIE acrescenta.
	const FString Level = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	UGameplayStatics::OpenLevel(this, FName(*Level));
	return true;
}

void AChronosPlayerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	CombatComponent->ResetAirDash();
}
