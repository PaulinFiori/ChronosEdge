#pragma once

#include "CoreMinimal.h"
#include "Enemies/ChronosEnemyBase.h"
#include "ChronosEnemyDrone.generated.h"

class AChronosProjectile;
class UStaticMeshComponent;

/**
 * Drone Aereo (GDD secao 5.3): flutua acima do jogador, atira a distancia e, puxado pelo gancho,
 * desce a altura de combate e fica em Stagger. Ao morrer cai e some.
 * Move-se sozinho (sem NavMesh); aggro e leash continuam no AChronosEnemyAIController.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosEnemyDrone : public AChronosEnemyBase
{
	GENERATED_BODY()

public:
	AChronosEnemyDrone();

	/** Altura do centro do Drone acima do chao (o do jogador na perseguicao, ou o que estiver embaixo), em cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Drone", meta = (ClampMin = "0.0"))
	float HoverHeight = 350.0f;

	/** Velocidade horizontal, em cm/s na escala do inimigo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Drone", meta = (ClampMin = "0.0"))
	float FlySpeed = 400.0f;

	/** Velocidade de subida e descida, em cm/s na escala do inimigo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Drone", meta = (ClampMin = "0.0"))
	float ClimbSpeed = 300.0f;

	/** Distancia horizontal que o Drone tenta manter do jogador, em cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Drone", meta = (ClampMin = "0.0"))
	float PreferredRange = 600.0f;

	/** Jogador mais perto (na horizontal) que isto faz o Drone recuar ate PreferredRange. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Drone", meta = (ClampMin = "0.0"))
	float RetreatRange = 350.0f;

	/** Stagger ao chegar do puxao, em segundos na escala do inimigo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Drone", meta = (ClampMin = "0.0"))
	float PulledStaggerDuration = 1.2f;

	/** Tempo de queda antes de sumir, em segundos. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Drone", meta = (ClampMin = "0.1"))
	float DeathFallDuration = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Drone")
	TSubclassOf<AChronosProjectile> ProjectileClass;

	/** Giro das helices, em graus por segundo na escala do inimigo (Chronos e hitstop o desaceleram). So visual. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Drone", meta = (ClampMin = "0.0"))
	float PropellerSpinSpeed = 1440.0f;

	UStaticMeshComponent* GetBodyComponent() const { return Body; }
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetPropellers() const { return Propellers; }

	virtual void Tick(float DeltaSeconds) override;

	virtual bool UsesNavPatrol() const override { return false; }
	virtual bool CanBePulledFrom(const AActor& Puller, float StopDistance, float MinTravel) const override;
	/** Sempre falso: o movimento e o UpdateLocomotion, nao o path following. */
	virtual bool GetEngagementDestination(const AActor& Target, FVector& OutDestination) override { return false; }

protected:
	virtual void BeginPlay() override;
	virtual void ResolveAttack(AActor* Target) override;
	virtual void UpdateLocomotion(float ScaledDelta) override;
	virtual bool FindPullDestination(const AActor& Puller, const FVector& Desired, FVector& OutDestination) const override;
	virtual EMovementMode GetPullExitMovementMode() const override { return MOVE_Flying; }
	virtual void OnPullFinished() override;
	virtual void HandleDeath() override;

private:
	/** Altura do chao sob o Drone; false sobre um abismo. */
	bool FindGroundHeight(float& OutHeight) const;

	/** Corpo do modelo; some, com as helices, se um Blueprint filho der uma SkeletalMesh. */
	UPROPERTY(VisibleAnywhere, Category = "Visual|Drone")
	TObjectPtr<UStaticMeshComponent> Body;

	/** Uma malha por rotor, todas iguais; o pivo e o eixo de giro. */
	UPROPERTY(VisibleAnywhere, Category = "Visual|Drone")
	TArray<TObjectPtr<UStaticMeshComponent>> Propellers;

	FVector HomeLocation = FVector::ZeroVector;
	/** Ultimo chao em que o jogador pisou na perseguicao: pular nao faz o Drone subir junto. */
	TOptional<float> PlayerFloorHeight;
	bool bIsRetreating = false;
};
