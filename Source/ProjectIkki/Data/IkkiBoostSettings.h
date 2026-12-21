#pragma once

#include "CoreMinimal.h"
#include "IkkiBoostSettings.generated.h"

/** Réglages du boost (Espace) et de sa réserve. Unités : cm, s. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiBoostSettings
{
	GENERATED_BODY()

	/** Vitesse visée pendant le boost, en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost")
	float BoostSpeed = 14000.f;

	/** Accélération pendant le boost, en cm/s². */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost")
	float BoostAcceleration = 12000.f;

	/** Réserve pleine, en secondes de boost. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost")
	float MaxReserve = 3.f;

	/** Recharge de la réserve, en secondes de boost regagnées par seconde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost")
	float RechargeRate = 0.4f;

	/** Attente après un boost avant que la réserve ne se recharge, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost")
	float RechargeDelay = 0.f;

	/**
	 * Réserve vidée à zéro : le boost est bloqué jusqu'à ce qu'elle remonte à cette part (0 à 1).
	 * 1 = recharge complète (Ced), 0 = pas de pénalité. Une réserve qu'on n'a pas vidée n'est pas concernée.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost", meta = (ClampMin = "0", ClampMax = "1"))
	float RestartFraction = 1.f;
};
