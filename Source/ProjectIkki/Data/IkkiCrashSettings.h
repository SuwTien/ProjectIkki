#pragma once

#include "CoreMinimal.h"
#include "IkkiCrashSettings.generated.h"

/** Réglages de la perte de vie quand l'avion heurte le décor. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiCrashSettings
{
	GENERATED_BODY()

	/** Part de la vie maximale perdue à chaque choc (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choc")
	float HealthPart = 1.f / 6.f;

	/** Un choc compte s'il est au moins aussi frontal que ça (0 = rasant, 1 = de face) : le rase-mottes ne coûte rien. 0,15 = environ 9 degrés. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choc")
	float MinFrontal = 0.15f;

	/** Glisser le long d'un obstacle ne compte que pour un choc : il faut l'avoir quitté depuis ce temps, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Choc")
	float RepeatDelay = 1.f;
};
