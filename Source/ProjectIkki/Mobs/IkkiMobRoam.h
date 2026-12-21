#pragma once

#include "CoreMinimal.h"

/**
 * Où un mob a le droit d'aller (serveur seulement) : autour du point de son groupe, ou partout dans la zone ;
 * et, s'il fuit, loin de celui qui l'a touché, plus vite.
 */
struct FIkkiMobRoam
{
	/** Point du groupe (vu du ciel). */
	FVector2D Home = FVector2D::ZeroVector;

	/** Rayon autour du point du groupe, en cm (0 = toute la zone). */
	float Radius = 0.f;

	/** Vrai pendant une fuite : le prochain point est loin de FleeFrom. */
	bool bFleeing = false;
	FVector2D FleeFrom = FVector2D::ZeroVector;

	/** Vitesse de fuite = vitesse de balade x ce facteur. */
	static constexpr float FleeSpeedFactor = 2.5f;
};
