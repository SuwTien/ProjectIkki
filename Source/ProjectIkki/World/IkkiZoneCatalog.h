#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiZoneSettings.h"

/** Liste des zones du jeu (provisoire, en attendant des Data Assets). Index 0 = première zone. */
namespace IkkiZones
{
	PROJECTIKKI_API int32 GetCount();

	/** Zone demandée, ou la première si l'index n'existe pas. */
	PROJECTIKKI_API const FIkkiZoneSettings& Get(int32 Index);

	/** Valeur spéciale de destination : retour en ville (pour l'instant : le menu, hangar compris). */
	constexpr int32 Town = -1;
}
