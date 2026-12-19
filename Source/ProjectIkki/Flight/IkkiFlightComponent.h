#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiFlightSettings.h"
#include "Flight/IkkiThrottle.h"
#include "IkkiFlightComponent.generated.h"

class UIkkiStrafeComponent;

/**
 * Vol de base : vitesse (trois régimes), direction à la souris, inclinaison dans les virages.
 *
 * La souris déplace un curseur virtuel dans un cercle (-1 à 1 sur chaque axe).
 * Plus le curseur est loin du centre, plus l'avion tourne vite ; il reste là où on le laisse.
 * C'est le seul composant qui déplace l'avion : il ajoute la glissade du strafe et gère les chocs.
 * L'acteur porte le cap et le tangage ; l'inclinaison n'est appliquée qu'au visuel,
 * pour que la caméra ne penche pas avec l'avion.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiFlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiFlightComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiFlightSettings Settings;

	/** Partie visuelle de l'avion, qui reçoit l'inclinaison. */
	void SetVisualRoot(USceneComponent* InVisualRoot);

	/** Mouvement brut de la souris depuis la dernière image. */
	void AddSteerInput(const FVector2D& MouseDelta);

	void SetThrottle(EIkkiThrottle InThrottle);

	/** Position du curseur virtuel dans le cercle de pilotage (-1 à 1, Y positif = vers le haut). */
	FVector2D GetSteerCursor() const { return SteerCursor; }

	/** Replace l'avion : position, cap, à plat, curseur au centre, vitesse normale. */
	void ResetState(const FVector& Location, float NewYaw);

	float GetSpeed() const { return Speed; }
	EIkkiThrottle GetThrottle() const { return Throttle; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float GetTargetSpeed() const;
	FVector2D GetEffectiveSteer() const;

	void UpdateSpeed(float DeltaTime);
	void UpdateRotation(float DeltaTime);
	void Move(float DeltaTime);
	void HandleImpact(const FHitResult& Hit);

	TWeakObjectPtr<USceneComponent> VisualRoot;

	/** Strafe facultatif : s'il existe, sa glissade et son inclinaison s'ajoutent au vol. */
	TWeakObjectPtr<UIkkiStrafeComponent> Strafe;

	FVector2D SteerCursor = FVector2D::ZeroVector;
	EIkkiThrottle Throttle = EIkkiThrottle::Normal;
	float Speed = 0.f;
	float Yaw = 0.f;
	float Pitch = 0.f;
	float Bank = 0.f;
};
