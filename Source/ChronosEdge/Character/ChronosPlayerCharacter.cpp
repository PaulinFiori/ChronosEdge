#include "Character/ChronosPlayerCharacter.h"

#include "Chronos/ChronosComponent.h"
#include "Combat/ChronosCombatComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

AChronosPlayerCharacter::AChronosPlayerCharacter()
{
	ChronosComponent = CreateDefaultSubobject<UChronosComponent>(TEXT("Chronos"));
	CombatComponent = CreateDefaultSubobject<UChronosCombatComponent>(TEXT("Combat"));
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

void AChronosPlayerCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	CombatComponent->ResetAirDash();
}
