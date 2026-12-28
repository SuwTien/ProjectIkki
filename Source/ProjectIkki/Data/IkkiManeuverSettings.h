#pragma once

#include "CoreMinimal.h"
#include "IkkiManeuverSettings.generated.h"

/** Réglages des manœuvres lancées par une compétence. Recul, durée et recharge du saut arrière : Data/Competences.csv. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiManeuverSettings
{
	GENERATED_BODY()

	/** Temps du demi-tour de la volte-face, en s. 0 = en une image : on ne voit pas l'avion tourner, seule la caméra le contourne (Ced). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Manoeuvre")
	float HalfTurnDuration = 0.f;

	/** Temps minimal entre deux manœuvres, en s : couvre l'attente de la recharge envoyée par le serveur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Manoeuvre")
	float MinInterval = 1.f;
};
