#pragma once

#include "CoreMinimal.h"
#include "IkkiGroundSkimSettings.generated.h"

/** Réglages du rase-mottes : la vitesse possible est plus haute près du sol. Unités : cm, s. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiGroundSkimSettings
{
	GENERATED_BODY()

	/** Vitesse ajoutée au ras du sol, en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rase-mottes")
	float MaxSpeedBonus = 4000.f;

	/** En dessous de cette hauteur, le bonus est complet, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rase-mottes")
	float FullBonusHeight = 1500.f;

	/** Au-dessus de cette hauteur, plus de bonus, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rase-mottes")
	float NoBonusHeight = 8000.f;
};
