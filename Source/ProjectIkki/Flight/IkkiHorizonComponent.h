#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiHorizonSettings.h"
#include "IkkiHorizonComponent.generated.h"

/**
 * Horizon : décide du roulis qui remet l'avion à plat.
 * - Mode automatique (par défaut) : l'avion se redresse tout seul, tout le temps, sans brutalité
 *   (vitesse limitée, correction plus douce quand le nez est loin de l'horizontale).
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

	/** Roulis à appliquer cette image (degrés), selon le mode. */
	float ComputeRollCorrection(const FQuat& Orientation, float DeltaTime);

private:
	bool bAutoHorizon = true;

	bool bRelevelHeld = false;
};
