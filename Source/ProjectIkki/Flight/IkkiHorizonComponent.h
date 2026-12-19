#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiHorizonSettings.h"
#include "IkkiHorizonComponent.generated.h"

/**
 * Horizon : décide du roulis qui remet l'avion à plat.
 * - Mode automatique (par défaut) : l'avion se redresse tout seul, même en pleine boucle.
 * - Mode libre (X) : aucune correction, sauf les petites pressions sur R.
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

	/** R en mode libre : ajoute un petit redressement. Sans effet en mode automatique. */
	void RequestRelevel();

	bool IsAutoHorizon() const { return bAutoHorizon; }

	/** Roulis à appliquer cette image (degrés), selon le mode. */
	float ComputeRollCorrection(const FQuat& Orientation, float DeltaTime);

private:
	bool bAutoHorizon = true;

	/** Redressement encore à appliquer en mode libre, en degrés. */
	float PendingRelevel = 0.f;
};
