#pragma once

#include "CoreMinimal.h"
#include "IkkiAimSettings.generated.h"

/**
 * Réglages de la zone de visée d'une arme (visée arcade au centre de l'écran).
 * Le cercle affiché est celui du canon monté ; un missile a en plus son angle d'acquisition (FIkkiMissileSettings).
 */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiAimSettings
{
	GENERATED_BODY()

	/** Demi-angle du cône de visée autour du centre de l'écran, en degrés (taille du cercle central). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visee")
	float AimHalfAngle = 4.f;

	/** Portée de verrouillage (Maj), en cm. Plus loin que les missiles et le canon, qui ont leur propre portée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visee")
	float Range = 120000.f;
};
