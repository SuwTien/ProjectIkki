#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiStrafeSettings.h"
#include "IkkiStrafeComponent.generated.h"

class UIkkiBoostComponent;

/**
 * Strafe : glissade latérale avec Q/D, indépendante de la direction du nez (souris).
 * Ne déplace rien lui-même : UIkkiFlightComponent lit GetLateralSpeed() et GetBank()
 * pour un seul déplacement (et une seule gestion des collisions) par image.
 * Le double appui (tonneau) viendra ici plus tard.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiStrafeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiStrafeComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiStrafeSettings Settings;

	/** -1 = gauche (Q), 0 = rien, 1 = droite (D). */
	void SetStrafeInput(float Direction);

	/** Touche tenue : -1 = gauche, 0 = rien, 1 = droite (le Tank au sol s'en sert aussi). */
	float GetInput() const { return Input; }

	/** Vitesse latérale actuelle, en cm/s (positive = vers la droite de l'avion). */
	float GetLateralSpeed() const { return LateralSpeed; }

	/** Inclinaison voulue par le strafe, en degrés (0 = pas de strafe). Suit la touche, pas la glissade : l'avion penche tout de suite. */
	float GetBank() const { return Input * Settings.StrafeBankAngle; }

	/** Annule la glissade (choc, réapparition). */
	void ResetStrafe();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Boost facultatif : pendant qu'il pousse, la glissade est plus forte. */
	TWeakObjectPtr<UIkkiBoostComponent> Boost;

	float Input = 0.f;
	float LateralSpeed = 0.f;
};
