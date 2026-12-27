#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

/** Modèle 3D d'une classe d'avion : une ligne de Data/Avions.csv. Le modèle a le nez vers +X et l'origine au centre. */
struct FIkkiHullDefinition
{
	/** C, B, S ou T : la classe donnée par l'armure montée. */
	TCHAR AircraftClass = 0;
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Plus grande dimension horizontale voulue en jeu, en cm. */
	float Length = 0.f;
};
