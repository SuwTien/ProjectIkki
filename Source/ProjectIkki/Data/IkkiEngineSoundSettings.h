#pragma once

#include "CoreMinimal.h"
#include "IkkiEngineSoundSettings.generated.h"

/**
 * Réglages des sons du réacteur et du boost : de combien ils bougent avec le vol.
 * Le volume de chaque son est dans Data/Sons.csv.
 */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiEngineSoundSettings
{
	GENERATED_BODY()

	/** Réacteur plus aigu en vol rapide et plus grave en vol lent, de cette part (0,06 = 6 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Son")
	float PitchChange = 0.06f;

	/** Réacteur plus fort en vol rapide et moins fort en vol lent, de cette part. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Son")
	float VolumeChange = 0.15f;

	/** Durée pour que le réacteur apparaisse (arrivée en vol) ou se taise (avion abattu), en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Son", meta = (ClampMin = "0.01"))
	float EngineFade = 0.5f;

	/** Temps que met le souffle du boost tenu à monter, puis à retomber, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Son", meta = (ClampMin = "0.01"))
	float BoostFadeIn = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Son", meta = (ClampMin = "0.01"))
	float BoostFadeOut = 0.15f;
};
