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

	/** Pendant le boost, la glissade est multipliée par ce nombre (1 = comme en vol normal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float BoostStrafeFactor = 1.3f;

	/** Rapidité pour atteindre ou perdre la vitesse de glissade, en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float StrafeAcceleration = 9000.f;

	/** Inclinaison gardée tant que le strafe est tenu, en degrés (du côté de la glissade), même si la souris tire de l'autre côté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float StrafeBankAngle = 70.f;

	/** Rapidité avec laquelle l'avion se penche et se redresse avec le strafe (plus petit = plus doux). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Strafe")
	float StrafeBankInterpSpeed = 4.f;
};
