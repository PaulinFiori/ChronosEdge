#pragma once

#include "Character/ChronosLockOnComponent.h"
#include "Character/ChronosPlayerCharacter.h"
#include "Enemies/ChronosEnemyBase.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Tests/ChronosTestListener.h"
#include "UObject/StrongObjectPtr.h"

/** Jogador na origem olhando para +X, com GameMode (a pausa depende dele). */
struct FLockOnWorld
{
	TStrongObjectPtr<UGameInstance> GameInstance;
	TStrongObjectPtr<UChronosTestListener> Listener;
	UWorld* World = nullptr;
	AChronosPlayerCharacter* Player = nullptr;
	APlayerController* PlayerController = nullptr;
	UChronosLockOnComponent* LockOn = nullptr;

	FLockOnWorld()
	{
		GameInstance.Reset(NewObject<UGameInstance>(GEngine));
		GameInstance->InitializeStandalone();
		World = GameInstance->GetWorld();
		World->SetGameMode(FURL());
		World->InitializeActorsForPlay(FURL());
		World->BeginPlay();
		World->GetWorldSettings()->NotifyBeginPlay();

		Player = World->SpawnActor<AChronosPlayerCharacter>();
		PlayerController = World->SpawnActor<APlayerController>();
		PlayerController->Possess(Player);
		PlayerController->SetControlRotation(FRotator::ZeroRotator);
		Player->GetCharacterMovement()->DisableMovement();
		LockOn = Player->GetLockOnComponent();

		Listener.Reset(NewObject<UChronosTestListener>());
		LockOn->OnLockOnTargetChanged.AddDynamic(Listener.Get(), &UChronosTestListener::HandleTargetChanged);
		Player->OnPauseToggled.AddDynamic(Listener.Get(), &UChronosTestListener::HandlePauseToggled);
	}

	~FLockOnWorld()
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GameInstance->Shutdown();
	}

	AChronosEnemyBase* SpawnEnemy(float X, float Y)
	{
		AChronosEnemyBase* Enemy = World->SpawnActor<AChronosEnemyBase>(FVector(X, Y, 0.0f), FRotator::ZeroRotator);
		Enemy->GetCharacterMovement()->DisableMovement();
		Enemy->bAutoAttack = false;
		return Enemy;
	}

	/** Avanca o mundo em passos de 10 ms. */
	void Advance(int32 Milliseconds)
	{
		for (int32 Elapsed = 0; Elapsed < Milliseconds; Elapsed += 10)
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 0.01f);
		}
	}
};
