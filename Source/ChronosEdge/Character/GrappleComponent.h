#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GrappleComponent.generated.h"

class AChronosEnemyBase;

/**
 * Componente de gancho (Grapple) do jogador.
 * Busca por cone a partir da camera, com linha de visao: num ponto de ancoragem lanca o Character
 * ate ele; num inimigo (travado no lock-on ou o mais centrado na mira) puxa o inimigo ate o jogador.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UGrappleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGrappleComponent();

	// TODO (Vertical Slice): StaminaCost e GrappleCooldown

	/** Alcance maximo do gancho em cm (1800.0 = 18 m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple", meta = (ClampMin = "0.0"))
	float GrappleRange = 1800.0f;

	/** Angulo maximo em graus a partir do centro da camera para considerar um alvo valido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxAimAngleDegrees = 25.0f;

	/** Cone usado com lock-on ativo: a camera esta presa no inimigo e nao da para mirar no ponto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float LockOnAimAngleDegrees = 60.0f;

	/** Quando true, faz um LineTraceSingle para garantir que nao ha obstrucao ate o GrapplePoint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	bool bRequireLineOfSight = true;

	/** Velocidade base aplicada ao lancar o Character em direcao ao alvo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	float LaunchSpeed = 1600.0f;

	/** Impulso vertical adicional no eixo Z para superar bordas/plataformas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	float VerticalBoost = 350.0f;

	/** Atores desta classe valem como ponto de ancoragem mesmo sem a tag "GrapplePoint". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	TSoftClassPtr<AActor> GrapplePointClass;

	/** Distancia horizontal (cm, entre centros) em que o inimigo puxado para. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Enemy", meta = (ClampMin = "0.0"))
	float EnemyPullStopDistance = 180.0f;

	/** Velocidade do inimigo puxado, em cm/s na escala de tempo dele. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Enemy", meta = (ClampMin = "1.0"))
	float EnemyPullSpeed = 1600.0f;

	/** Pausa do inimigo depois de chegar, em segundos na escala de tempo dele. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Enemy", meta = (ClampMin = "0.0"))
	float EnemyPullStunDuration = 0.35f;

	/** Exibe linhas e esferas de debug na cena durante os testes na arena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	bool bDrawDebug = true;

	/** Busca o melhor ponto de ancoragem (tag ou GrapplePointClass) no alcance, cone de mira e linha de visao. */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	AActor* FindBestGrappleTarget() const;

	/**
	 * Inimigo que o gancho puxaria: com lock-on, so o alvo travado; sem, o mais centrado no cone.
	 * Ignora quem ja esta a EnemyPullStopDistance ou menos.
	 */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	AChronosEnemyBase* FindEnemyPullTarget() const;

	/**
	 * Dispara o gancho: puxa o inimigo travado, senao o que estiver mais centrado entre inimigo e ponto.
	 * Retorna true se puxou um inimigo ou lancou o dono. Nao faz nada com o jogador morto.
	 */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	bool TryGrapple();

private:
	bool GetView(FVector& OutLocation, FVector& OutForward) const;
	bool HasLineOfSight(const FVector& From, const AActor& Target) const;
	/** Cosseno do angulo entre a mira e o alvo; 1 = no centro. */
	float GetAimDot(const AActor& Target) const;
};
