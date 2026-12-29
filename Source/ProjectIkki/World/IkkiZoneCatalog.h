#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiZoneSettings.h"

class UWorld;

/**
 * Les zones du jeu, lues dans Data/Zones.csv, leurs portails (Data/Portails.csv) et leurs pads (Data/Pads.csv).
 * Dans les tableaux, les zones sont numérotées à partir de 1 (comme Peuplement.csv) ; dans le code, index 0 = zone 1.
 */
namespace IkkiZones
{
	PROJECTIKKI_API int32 GetCount();

	/** Zone demandée, ou la première si l'index n'existe pas. */
	PROJECTIKKI_API const FIkkiZoneSettings& Get(int32 Index);

	/** Portails posés dans cette zone, ou en ville (Town). */
	PROJECTIKKI_API TArray<FIkkiPortalSpot> GetPortals(int32 Index);

	/** Pads d'atterrissage de cette zone. */
	PROJECTIKKI_API TArray<FIkkiPadSpot> GetPads(int32 Index);

	/** Niveau Unreal à charger pour cette destination : celui de la zone, sinon le niveau vide (relief par le code, ville, accueil). */
	PROJECTIKKI_API FString GetLevelPath(int32 Destination);

	/** Zone dont le niveau Unreal est chargé dans ce monde (Play lancé depuis ce niveau), ou NoZone. */
	PROJECTIKKI_API int32 FindByLevel(const UWorld* World);

	/** Nom d'une destination de portail : zone, ville ou accueil. */
	PROJECTIKKI_API FString GetDestinationName(int32 Destination);

	/** Valeur spéciale : la ville (AIkkiTown), où l'on marche. */
	constexpr int32 Town = -1;

	/** Valeur spéciale : arrivée sans portail (point de départ normal). */
	constexpr int32 NoZone = -2;

	/** Valeur spéciale de destination : page d'accueil (choix du personnage). */
	constexpr int32 Menu = -3;
}
