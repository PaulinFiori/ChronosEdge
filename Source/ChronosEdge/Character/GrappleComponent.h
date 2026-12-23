#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "GrappleComponent.generated.h"

class AChronosEnemyBase;
class UStaticMesh;
class UStaticMeshComponent;

/** O que a mira do gancho tem na frente. */
UENUM(BlueprintType)
enum class EChronosGrappleAim : uint8
{
	/** Nenhum alvo no cone. */
	None,
	/** Alvo valido: o gancho dispara. */
	Ready,
	/** Alvo valido, mas em recarga ou sem stamina. */
	NotReady,
	/** Ponto de ancoragem na mira, alem do alcance. */
	OutOfRange
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGrappleCooldownStarted, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGrappleCooldownEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGrappleFired);

/**
 * Componente de gancho (Grapple) do jogador.
 * Busca por cone a partir da camera, com linha de visao: num ponto de ancoragem puxa o Character
 * em linha reta ate ele, onde o solta parado; num inimigo (travado no lock-on ou o mais centrado na mira) puxa o inimigo ate o jogador.
 */
UCLASS(ClassGroup = (ChronosEdge), Blueprintable, meta = (BlueprintSpawnableComponent))
class CHRONOSEDGE_API UGrappleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGrappleComponent();

	/** Stamina gasta por gancho (GDD secao 5.2). Sem stamina suficiente o gancho nao dispara. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Cost", meta = (ClampMin = "0.0"))
	float GrappleStaminaCost = 15.0f;

	/**
	 * Recarga depois de um gancho bem-sucedido, em segundos de tempo real do jogador:
	 * o Chronos e o hitstop nao a alteram; a pausa a congela.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Cost", meta = (ClampMin = "0.0"))
	float GrappleCooldown = 2.0f;

	/** Disparado quando um gancho bem-sucedido inicia a recarga. */
	UPROPERTY(BlueprintAssignable, Category = "Grapple|Cost")
	FOnGrappleCooldownStarted OnCooldownStarted;

	/** Disparado quando a recarga termina. */
	UPROPERTY(BlueprintAssignable, Category = "Grapple|Cost")
	FOnGrappleCooldownEnded OnCooldownEnded;

	/** Disparado a cada gancho bem-sucedido, com ou sem recarga configurada. */
	UPROPERTY(BlueprintAssignable, Category = "Grapple")
	FOnGrappleFired OnGrappleFired;

	/** Segundos que faltam para o gancho recarregar; 0 = pronto. */
	UFUNCTION(BlueprintPure, Category = "Grapple|Cost")
	float GetCooldownRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Grapple|Cost")
	bool IsOnCooldown() const { return GetCooldownRemaining() > 0.0f; }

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

	/** Nome do root motion da puxada; o StopDash do combate tambem a cancela. */
	static const FName PullSourceName;

	/** True enquanto o Character esta sendo puxado ate um ponto de ancoragem. */
	UFUNCTION(BlueprintPure, Category = "Grapple")
	bool IsPulling() const;

	/** Velocidade da puxada ate o ponto de ancoragem, em cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	float LaunchSpeed = 1600.0f;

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

	/** Arma que aparece na mao ao disparar; vazio, nada aparece. Lida no BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun")
	TSoftObjectPtr<UStaticMesh> GunMesh;

	/** Osso da malha do dono que segura a arma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun")
	FName GunBone = TEXT("LeftHand");

	/** A malha original tem 120 cm de comprimento. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun", meta = (ClampMin = "0.01"))
	float GunScale = 0.4f;

	/** Ponto do cabo, no espaco da malha, que fica na mao. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun")
	FVector GunGripPoint = FVector(12.0f, -3.0f, 14.0f);

	/** Gira a malha ate o cano apontar para +X (o modelo aponta para -X). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun")
	FRotator GunMeshRotation = FRotator(0.0f, 180.0f, 0.0f);

	/** Tempo minimo, em segundos, que a arma fica a vista depois do disparo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun", meta = (ClampMin = "0.0"))
	float GunMinVisibleTime = 0.6f;

	/** Boca do cano no espaco da malha da arma: de onde o cabo sai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Gun")
	FVector GunMuzzlePoint = FVector(-88.0f, -3.0f, 11.0f);

	/** Espessura do cabo, em cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple|Cable", meta = (ClampMin = "0.1"))
	float CableThickness = 2.5f;

	/** Cabo ate o alvo, visivel so enquanto ha puxada. Sem arma, sai do centro do dono. */
	UStaticMeshComponent* GetCableComponent() const { return Cable; }

	/** Nulo sem malha ou sem o osso. */
	UStaticMeshComponent* GetGunComponent() const { return Gun; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Exibe linhas e esferas de debug na cena durante os testes na arena. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grapple")
	bool bDrawDebug = false;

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
	 * Retorna true se puxou um inimigo ou o dono, e so entao gasta stamina e inicia a recarga.
	 * Nao faz nada com o jogador morto, em recarga ou sem stamina.
	 */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	bool TryGrapple();

	/** Para a mira da HUD: estado e alvo (nulo com None), sem desenhar debug nem gastar nada. */
	UFUNCTION(BlueprintCallable, Category = "Grapple")
	EChronosGrappleAim GetAim(AActor*& OutTarget) const;

protected:
	virtual void BeginPlay() override;

private:
	void CreateGun();
	void CreateCable();
	/** Estica o cabo da arma ao alvo, ou o esconde sem puxada. */
	void UpdateCable(const AActor& Target);
	void ShowGun(const AActor& Target);
	/** Poe a arma na mao, apontada para o alvo, e atualiza o cabo. */
	void AimGun();
	AActor* FindPoint(float Range, bool bDraw) const;
	AChronosEnemyBase* FindEnemy(bool bDraw) const;
	/** O alvo que o gancho usaria agora: inimigo ou ponto de ancoragem. */
	AActor* SelectTarget(bool bDraw) const;
	void PullOwnerTo(ACharacter& Character, AActor& Anchor) const;
	void StartCooldown();
	void FinishCooldown();
	bool GetView(FVector& OutLocation, FVector& OutForward) const;
	bool HasLineOfSight(const FVector& From, const AActor& Target, bool bDraw) const;
	/** Cosseno do angulo entre a mira e o alvo; 1 = no centro. */
	float GetAimDot(const AActor& Target) const;

	FTimerHandle CooldownTimer;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Gun;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Cable;

	TWeakObjectPtr<const AActor> GunTarget;
	float GunTimeLeft = 0.0f;
};
