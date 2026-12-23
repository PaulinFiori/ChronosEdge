#pragma once

#include "CoreMinimal.h"
#include "Enemies/ChronosEnemyBase.h"
#include "ChronosEnemyRanged.generated.h"

class AChronosProjectile;

/**
 * Atirador (GDD secao 5.3): mantem distancia e dispara um projetil ao fim da telegrafia.
 * HP, postura, stagger, barras e hit flash sao os da base. AttackRange e o alcance de tiro.
 */
UCLASS(Blueprintable)
class CHRONOSEDGE_API AChronosEnemyRanged : public AChronosEnemyBase
{
	GENERATED_BODY()

public:
	AChronosEnemyRanged();

	/** Distancia que o inimigo tenta manter do jogador, em cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Ranged", meta = (ClampMin = "0.0"))
	float PreferredRange = 650.0f;

	/** Jogador mais perto que isto faz o inimigo recuar ate PreferredRange. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Ranged", meta = (ClampMin = "0.0"))
	float RetreatRange = 450.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Ranged")
	TSubclassOf<AChronosProjectile> ProjectileClass;

	/** Tamanho do Bottington em relacao a malha original (300 cm de altura). */
	static constexpr float BodyScale = 0.55f;

	class UStaticMeshComponent* GetBodyComponent() const { return Body; }

	virtual void Tick(float DeltaSeconds) override;
	virtual bool GetEngagementDestination(const AActor& Target, FVector& OutDestination) override;

protected:
	virtual void BeginPlay() override;
	virtual void ResolveAttack(AActor* Target) override;

private:
	/** Robo Bottington (pacote LowerSector_Mod), escondido se um Blueprint filho der uma SkeletalMesh. */
	UPROPERTY(VisibleAnywhere, Category = "Combat|Ranged")
	TObjectPtr<class UStaticMeshComponent> Body;

	/** Tampa fechada, e aberta durante a telegrafia do tiro. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Ranged")
	TObjectPtr<class UStaticMesh> ClosedMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Ranged")
	TObjectPtr<class UStaticMesh> FiringMesh;

	/** Recuando: so para ao voltar perto do PreferredRange, nao ao cruzar o RetreatRange. */
	bool bIsRetreating = false;
};
