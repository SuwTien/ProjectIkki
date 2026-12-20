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

	/** Mode automatique : vitesse de roulis maximale pour se remettre à plat, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float MaxLevelRollRate = 115.f;

	/** Mode automatique : commande de tangage (0 à 1, après la zone morte) où l'horizon commence à céder. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float ManeuverStartInput = 0.15f;

	/** Mode automatique : commande de tangage au-delà de laquelle l'horizon ne corrige plus (montée, boucle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float ManeuverFullInput = 0.5f;

	/** En mode libre, vitesse de redressement pendant que R est maintenu, en degrés/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Horizon")
	float RelevelRollRate = 225.f;
};
