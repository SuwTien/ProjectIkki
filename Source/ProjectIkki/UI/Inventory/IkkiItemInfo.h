#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemInstance.h"
#include "UI/Kit/IkkiInfoCard.h"

class IToolTip;
class UIkkiInventory;
struct FIkkiItemDefinition;

/** Seul endroit qui dit ce que montre la fiche d'un objet au survol, la même partout (inventaire, coffre, boutiques, atelier, hangar). */
namespace IkkiItemInfo
{
	/** Fiche d'un objet : ses effets, comparés à la pièce montée si c'est une autre ; pour un vaisseau, toute sa fiche. Bonuses : ceux de l'exemplaire (nullptr = le modèle). */
	PROJECTIKKI_API FIkkiInfoCard Make(const FIkkiItemDefinition& Item, const UIkkiInventory* Inventory, const FIkkiItemBonuses* Bonuses = nullptr);

	/** Bulle d'aide d'un objet du catalogue, pour une carte de boutique (argument ToolTip) ; Bonuses : ceux de l'exemplaire, s'il y en a un. */
	PROJECTIKKI_API TSharedPtr<IToolTip> MakeToolTip(FName ItemId, const UIkkiInventory* Inventory, const FIkkiItemBonuses& Bonuses = FIkkiItemBonuses());
}
