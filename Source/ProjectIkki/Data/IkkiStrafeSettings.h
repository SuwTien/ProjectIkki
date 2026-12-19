#pragma once

#include "CoreMinimal.h"
#include "IkkiStrafeSettings.generated.h"

/** Réglages du strafe (glissade latérale). Unités : cm, s, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiStrafeSettings
{
	GENERATED_BODY()

	/** Vitesse de glissade sur le côté, en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float StrafeSpeed = 3000.f;

	/** Rapidité pour atteindre ou perdre la vitesse de glissade, en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float StrafeAcceleration = 9000.f;

	/** Inclinaison ajoutée pendant le strafe, en degrés (du côté de la glissade). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float StrafeBankAngle = 35.f;
};
