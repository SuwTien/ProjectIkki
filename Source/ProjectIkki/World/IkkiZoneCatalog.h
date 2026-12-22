#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiZoneSettings.h"

/**
 * Les zones du jeu, lues dans Data/Zones.csv, et leurs portails, lus dans Data/Portails.csv.
 * Dans les tableaux, les zones sont numérotées à partir de 1 (comme Peuplement.csv) ; dans le code, index 0 = zone 1.
 */
namespace IkkiZones
{
	PROJECTIKKI_API int32 GetCount();

	/** Zone demandée, ou la première si l'index n'existe pas. */
	PROJECTIKKI_API const FIkkiZoneSettings& Get(int32 Index);

	/** Portails posés dans cette zone. */
	PROJECTIKKI_API TArray<FIkkiPortalSpot> GetPortals(int32 Index);

	/** Valeur spéciale de destination : retour en ville (pour l'instant : le menu, hangar compris). */
	constexpr int32 Town = -1;

	/** Valeur spéciale : arrivée sans portail (point de départ normal). */
	constexpr int32 NoZone = -2;
}
