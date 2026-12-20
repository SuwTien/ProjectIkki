#pragma once

#include "CoreMinimal.h"
#include "IkkiNetSettings.generated.h"

/** Réglages de la synchronisation des avions en ligne. Unités : s, cm. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiNetSettings
{
	GENERATED_BODY()

	/** Envois de position par seconde, depuis le joueur qui pilote. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Réseau")
	float SendRate = 30.f;

	/** Retard volontaire d'affichage des autres avions : absorbe les paquets irréguliers, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Réseau")
	float InterpolationDelay = 0.1f;

	/** Si plus rien n'arrive, on prolonge la trajectoire au plus ce temps, en s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Réseau")
	float MaxExtrapolation = 0.25f;

	/** Saut plus grand entre deux positions (réapparition) : on téléporte au lieu de glisser, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Réseau")
	float SnapDistance = 10000.f;
};
