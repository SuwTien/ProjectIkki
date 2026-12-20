#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiHorizonSettings.h"
#include "IkkiHorizonComponent.generated.h"

/**
 * Horizon : décide du roulis qui remet l'avion à plat.
 * - Mode automatique (par défaut) : l'avion se redresse tout seul, mais laisse faire pendant
 *   une manœuvre (souris tirée vers le haut ou le bas) et corrige plus doucement quand le nez
 *   est loin de l'horizontale : on peut boucler, l'avion se remet droit après.
 * - Mode libre (X) : aucune correction, sauf pendant que R est maintenu (redressement progressif).
 * Ne tourne rien lui-même : UIkkiFlightComponent lui demande la correction à chaque image.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiHorizonComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiHorizonSettings Settings;

	/** X : bascule entre horizon automatique et mode libre. */
	void ToggleMode();

	/** R maintenu en mode libre : redresse l'avion progressivement. Sans effet en mode automatique. */
	void SetRelevelHeld(bool bHeld);

	bool IsAutoHorizon() const { return bAutoHorizon; }

	/** Roulis à appliquer cette image (degrés), selon le mode. PitchInput : commande de tangage (-1 à 1). */
	float ComputeRollCorrection(const FQuat& Orientation, float PitchInput, float DeltaTime);

private:
	bool bAutoHorizon = true;

	bool bRelevelHeld = false;
};
