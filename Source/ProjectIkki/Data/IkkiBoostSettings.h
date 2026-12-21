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

	/** Réserve vidée, touche toujours enfoncée : le boost repart tout seul dès que la réserve atteint ce seuil, en secondes de boost. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boost")
	float RestartReserve = 0.5f;
};
