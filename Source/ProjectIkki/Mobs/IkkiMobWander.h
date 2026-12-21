#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Data/IkkiMobSettings.h"
#include "Mobs/IkkiMobLeg.h"
#include "Mobs/IkkiMobRoam.h"

class UIkkiTerrainComponent;
class UWorld;

/**
 * Balade des mobs (serveur seulement). Volants : choisit le prochain bout de chemin. Le point d'arrivée
 * reste dans la zone (loin du bord), le chemin passe au-dessus du relief et ne traverse pas le décor.
 */
namespace IkkiMobWander
{
	/** Mob volant : prochain bout de chemin, au-dessus du relief, sans traverser le décor. */
	PROJECTIKKI_API FIkkiMobLeg PickLeg(const UWorld& World, const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
		float ZoneHalfSize, const FIkkiMobRoam& Roam, const FVector& From, float Now, FRandomStream& Random);

	/** Mob volant : point de départ au hasard (près du point du groupe), au-dessus du relief. */
	PROJECTIKKI_API FVector PickSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize,
		const FIkkiMobRoam& Roam, FRandomStream& Random);

	/** Mob au sol : prochain point posé sur le relief (le chemin suit le sol, vu du ciel en ligne droite). */
	PROJECTIKKI_API FIkkiMobLeg PickGroundLeg(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings,
		float ZoneHalfSize, const FIkkiMobRoam& Roam, const FVector& From, float Now, FRandomStream& Random);

	/** Mob au sol : point de départ au hasard (près du point du groupe), sur le relief. */
	PROJECTIKKI_API FVector PickGroundSpawnPoint(const UIkkiTerrainComponent& Terrain, const FIkkiMobSettings& Settings, float ZoneHalfSize,
		const FIkkiMobRoam& Roam, FRandomStream& Random);
}
