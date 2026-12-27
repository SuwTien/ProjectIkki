#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

/** Modèle 3D d'un avion : une ligne de Data/Avions.csv. Le modèle a le nez vers +X et l'origine au centre. */
struct FIkkiHullDefinition
{
	/** Nom de l'avion, écrit dans la colonne Avion des vaisseaux (Data/Objets/Vaisseaux.csv). */
	FName Id;
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Plus grande dimension horizontale voulue en jeu, en cm. */
	float Length = 0.f;
};
