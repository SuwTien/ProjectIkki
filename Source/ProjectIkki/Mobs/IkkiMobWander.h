#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Data/IkkiMobSettings.h"
#include "Mobs/IkkiMobLeg.h"

class UIkkiTerrainComponent;
class UWorld;

/**
 * Balade des mobs volants (serveur seulement) : choisit le prochain bout de chemin. Le point d'arrivée
 * reste dans la zone (loin du bord), le chemin passe au-dessus du relief et ne traverse pas le décor.
 */
namespace IkkiMobWander
{
	PROJECTIKKI_API FIkkiMobLeg PickLeg(const UWorld& World, const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
		float ZoneHalfSize, const FVector& From, float Now, FRandomStream& Random);

	/** Point de départ au hasard dans la zone, au-dessus du relief. */
	PROJECTIKKI_API FVector PickSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize, FRandomStream& Random);
}
