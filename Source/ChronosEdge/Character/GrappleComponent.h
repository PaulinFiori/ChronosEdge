#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GrappleComponent.generated.h"

/**
 * Componente de gancho (Grapple) do jogador.
 * Realiza uma busca por cone/angulo a partir da camera em busca do melhor ponto de ancoragem
 * com linha de visao e lanca o Character em direcao ao alvo.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UGrappleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGrappleComponent();

	// TODO (Vertical Slice): StaminaCost, GrappleCooldown, tag "Enemy" e reset de dash aéreo

	/** Alcance maximo do gancho em cm (1800.0 = 18 m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple", meta = (ClampMin = "0.0"))
	float GrappleRange = 1800.0f;

	/** Angulo maximo em graus a partir do centro da camera para considerar um alvo valido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxAimAngleDegrees = 25.0f;

	/** Quando true, faz um LineTraceSingle para garantir que nao ha obstrucao ate o GrapplePoint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	bool bRequireLineOfSight = true;

	/** Velocidade base aplicada ao lancar o Character em direcao ao alvo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	float LaunchSpeed = 1600.0f;

	/** Impulso vertical adicional no eixo Z para superar bordas/plataformas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	float VerticalBoost = 350.0f;

	/** Exibe linhas e esferas de debug na cena durante os testes na arena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	bool bDrawDebug = true;

	/** Busca o melhor ator com a tag "GrapplePoint" dentro do alcance, cone de mira e linha de visao. */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	AActor* FindBestGrappleTarget() const;

	/** Tenta disparar o gancho no melhor alvo valido. Retorna true se encontrou um alvo e lancou o dono. */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	bool TryGrapple();
};
