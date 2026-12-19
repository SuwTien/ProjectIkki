#pragma once

#include "CoreMinimal.h"
#include "IkkiHorizonSettings.generated.h"

/** Réglages de l'horizon automatique et de la remise à plat. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiHorizonSettings
{
	GENERATED_BODY()

	/** Force du retour à plat en mode automatique (plus grand = plus rapide). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float AutoLevelStrength = 2.5f;

	/** Vitesse de roulis maximale pour se remettre à plat, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float MaxLevelRollRate = 220.f;

	/** En mode libre, angle de redressement apporté par chaque pression sur R, en degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float RelevelStepAngle = 45.f;
};
