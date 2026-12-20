#pragma once

#include "CoreMinimal.h"
#include "IkkiRollSettings.generated.h"

/** Réglages du tonneau d'esquive (double appui sur Q ou D). Unités : cm, s, degrés. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiRollSettings
{
	GENERATED_BODY()

	/** Délai maximal entre les deux appuis sur la même touche, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tonneau")
	float DoubleTapWindow = 0.3f;

	/** Durée d'un tonneau complet (un tour), en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tonneau")
	float RollDuration = 0.5f;

	/** Vitesse de l'écart sur le côté pendant le tonneau, en cm/s (s'ajoute au strafe). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tonneau")
	float RollLateralSpeed = 1700.f;

	/** Temps de recharge après un tonneau, en secondes (presque nul pour le futur chasseur). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tonneau")
	float Cooldown = 1.5f;
};
