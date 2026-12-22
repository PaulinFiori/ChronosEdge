#include "Character/ChronosPlayerCharacter.h"

#include "Chronos/ChronosComponent.h"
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
