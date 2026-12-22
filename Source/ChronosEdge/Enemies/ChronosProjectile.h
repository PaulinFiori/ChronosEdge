#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChronosProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;

/**
 * Projetil em linha reta. Registrado no UChronosTimeSubsystem: voa a 0.3x com o Chronos ligado.
 * Nao pode ser aparado; a esquiva perfeita faz ele atravessar o jogador.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosProjectile : public AActor
{
	GENERATED_BODY()

public:
	AChronosProjectile();

	/** Disparo de inimigo, mirando onde Target esta agora (nao persegue). Retorna o projetil criado. */
	static AChronosProjectile* FireAt(AActor& Shooter, TSubclassOf<AChronosProjectile> ProjectileClass,
		const AActor& Target, float Damage);

	/** cm por segundo na escala do projetil. O GDD nao define: valor de prototipo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.0"))
	float Speed = 1200.0f;

	/** Segundos de voo, na escala do projetil. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.1"))
	float MaxFlightTime = 3.0f;

	/** Definido pelo atirador no disparo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile", meta = (ClampMin = "0.0"))
	float Damage = 15.0f;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	float FlightTime = 0.0f;

	/** Quem ja esquivou este projetil. */
	TWeakObjectPtr<AActor> DodgedBy;
};
