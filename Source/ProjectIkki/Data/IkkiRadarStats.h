#pragma once

#include "CoreMinimal.h"

/** Les portées d'un radar (pièce électronique) telles qu'écrites dans Electronique.csv et sur sa fiche, en m. Passage aux unités du moteur : IkkiItemEffects::SetRadar. */
struct FIkkiRadarStats
{
	/** Jusqu'où on peut tirer au canon ; au-delà de la portée du canon lui-même, il perd en précision. */
	float CannonRange = 800.f;
	/** Jusqu'où on peut viser aux missiles. */
	float MissileRange = 1200.f;
};
