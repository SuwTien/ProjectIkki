#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiRecoveryComponent.generated.h"

class UIkkiFlightComponent;

/**
 * Garde l'avion jouable : altitude de départ, réapparition s'il sort de la zone,
 * passe sous le sol ou reste bloqué contre un obstacle, ou se fait abattre.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiRecoveryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiRecoveryComponent();

	/** Replace l'avion au point de départ, tourné vers le centre. */
	void Respawn();

	/** Vrai entre la mort et la réapparition (avion caché). */
	bool IsDowned() const { return bDowned; }

	/** Secondes avant la réapparition (machine du pilote ; 0 si l'avion vole). */
	float GetRespawnTimeLeft() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Serveur : l'avion est abattu. Caché quelques secondes, puis réapparaît au départ avec toute sa vie. */
	void HandleDeath(AActor* DeadActor);

	/** Serveur : fin de l'attente après la mort. */
	void FinishDowned();

	/** Toutes les machines : cache ou montre l'avion ; chez le pilote, arrête ou relance le vol. */
	void ApplyDowned();

	UFUNCTION()
	void OnRep_Downed() { ApplyDowned(); }

	UPROPERTY(ReplicatedUsing = OnRep_Downed)
	bool bDowned = false;

	/** Attente entre la mort et la réapparition, en s. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float RespawnDelay = 3.f;

	double DownedEndTime = 0.0;
	FTimerHandle DownedTimer;

	/** Serveur vers la machine du pilote (c'est elle qui fait voler l'avion). */
	UFUNCTION(Client, Reliable)
	void ClientRespawn();

	bool IsOutOfBounds(const FVector& Location) const;
	bool IsStuck(const FVector& Location, float DeltaTime);

	/** Altitude de départ et de réapparition, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float SpawnAltitude = 5000.f;

	/** Plafond de la zone, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float MaxAltitude = 500000.f;

	/** En dessous de cette altitude, l'avion est passé sous le sol, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float MinAltitude = -2000.f;

	/** Durée pendant laquelle l'avion n'avance presque plus avant de réapparaître, en s. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float StuckDelay = 1.5f;

	TWeakObjectPtr<UIkkiFlightComponent> Flight;
	FVector SpawnPoint = FVector::ZeroVector;
	FVector LastLocation = FVector::ZeroVector;
	float ZoneHalfSize = 0.f;
	float StuckTime = 0.f;
};
