#pragma once

#include "CoreMinimal.h"
#include "IkkiEngineFlameSettings.generated.h"

/**
 * Réglages de la flamme des réacteurs. Les longueurs sont en largeurs de réacteur ;
 * place, taille et couleur de chaque réacteur sont dans Data/Reacteurs.csv.
 */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiEngineFlameSettings
{
	GENERATED_BODY()

	/** À l'arrêt (posé). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flamme")
	float IdleLength = 1.5f;

	/** En vol rapide ; entre les deux, la flamme suit la vitesse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flamme")
	float FastLength = 6.f;

	/** À pleine vitesse de boost. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flamme")
	float BoostLength = 15.f;

	/** Flamme fixe d'un mob, qui n'a pas de composant de vol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flamme")
	float MobLength = 5.f;

	/** Vitesse à laquelle la flamme s'allonge et raccourcit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flamme")
	float Response = 8.f;
};
