#pragma once

#include "CoreMinimal.h"
#include "IkkiZoneSettings.generated.h"

/** Une zone (carte) du jeu : son nom et ce qui rend son terrain différent. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiZoneSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FString Name;

	/** Graine du relief : un autre nombre donne d'autres montagnes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	int32 Seed = 7;

	/** Hauteur des plus hauts sommets, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float MaxHeight = 200000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FLinearColor GroundColor = FLinearColor(0.18f, 0.32f, 0.16f);
};
