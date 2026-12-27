#pragma once

#include "CoreMinimal.h"
#include "IkkiOwnedShip.generated.h"

/** Un vaisseau acheté, avec les pièces montées dessus : chacun garde les siennes quand on en change. */
USTRUCT()
struct FIkkiOwnedShip
{
	GENERATED_BODY()

	/** Identifiant dans Data/Objets/Vaisseaux.csv. */
	UPROPERTY()
	FName Id;

	/** Identifiants montés, une case par type d'objet (celle du vaisseau contient son propre Id). */
	UPROPERTY()
	TArray<FName> Equipped;
};
