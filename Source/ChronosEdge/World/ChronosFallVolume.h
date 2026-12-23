#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChronosFallVolume.generated.h"

class ACharacter;
class UBoxComponent;

/**
 * Zona de queda sob os vaos do nivel. O jogador que cai nela volta ao ultimo ponto seguro,
 * sem dano (o GDD nao define dano de queda); um inimigo que cai morre.
 * Ponto seguro: ultimo lugar em que o jogador pisou com chao em volta, para nao voltar na beirada.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosFallVolume : public AActor
{
	GENERATED_BODY()

public:
	AChronosFallVolume();

	/** Chao exigido a esta distancia (cm) nas quatro direcoes para o ponto valer como seguro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fall", meta = (ClampMin = "0.0"))
	float SafeEdgeMargin = 150.0f;

	UBoxComponent* GetBox() const { return Box; }

	/** Para onde o jogador volta; zero antes de o primeiro jogador ser visto. */
	UFUNCTION(BlueprintPure, Category = "Fall")
	FVector GetSafeLocation() const { return SafeLocation.Get(FVector::ZeroVector); }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
	bool HasFloorAround(const ACharacter& Character) const;
	void ReturnToSafety(ACharacter& Character) const;

	UPROPERTY(VisibleAnywhere, Category = "Fall")
	TObjectPtr<UBoxComponent> Box;

	TOptional<FVector> SafeLocation;
};
