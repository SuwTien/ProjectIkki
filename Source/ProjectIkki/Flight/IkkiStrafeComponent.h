#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiStrafeSettings.h"
#include "IkkiStrafeComponent.generated.h"

/**
 * Strafe : glissade latérale avec Q/D, indépendante de la direction du nez (souris).
 * Ne déplace rien lui-même : UIkkiFlightComponent lit GetLateralSpeed() et GetBankOffset()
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

	/** Vitesse latérale actuelle, en cm/s (positive = vers la droite de l'avion). */
	float GetLateralSpeed() const { return LateralSpeed; }

	/** Inclinaison à ajouter au visuel, en degrés. */
	float GetBankOffset() const;

	/** Annule la glissade (choc, réapparition). */
	void ResetStrafe();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float Input = 0.f;
	float LateralSpeed = 0.f;
};
