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

	/** Portails posés dans cette zone, ou en ville (Town). */
	PROJECTIKKI_API TArray<FIkkiPortalSpot> GetPortals(int32 Index);

	/** Nom d'une destination de portail : zone, ville ou hangar. */
	PROJECTIKKI_API FString GetDestinationName(int32 Destination);

	/** Valeur spéciale : la ville (AIkkiTown), où l'on marche. */
	constexpr int32 Town = -1;

	/** Valeur spéciale : arrivée sans portail (point de départ normal). */
	constexpr int32 NoZone = -2;

	/** Valeur spéciale de destination : menu d'accueil, hangar compris (en attendant le hangar en ville, étape 26b). */
	constexpr int32 Menu = -3;
}
