#pragma once

#include "CoreMinimal.h"

class UWorld;
struct FIkkiZoneSettings;

/**
 * Lumière d'une zone : soleil (hauteur, direction, couleur, force), ciel et brume, réglés par Data/Zones.csv.
 * Crée ce qui manque au niveau ; chaque machine a sa propre lumière (rien ne passe par le réseau).
 */
namespace IkkiZoneLighting
{
	PROJECTIKKI_API void Apply(UWorld* World, const FIkkiZoneSettings& Zone);
}
