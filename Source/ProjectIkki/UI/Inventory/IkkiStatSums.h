#pragma once

#include "CoreMinimal.h"

class UIkkiInventory;
struct FIkkiInfoCard;
struct FIkkiItemBonuses;
struct FIkkiItemDefinition;

/**
 * Les additions de la fiche au survol (IkkiItemInfo) : la défense et l'évasion d'un vaisseau, les dégâts et la probabilité de toucher
 * d'une arme, une ligne par provenance (avion, points du pilote, enchantements, préfixe, suffixe, maîtrise), puis avec les buffs du pilote.
 */
namespace IkkiStatSums
{
	/** Comme si cet exemplaire était monté sur l'avion piloté. N'ajoute rien pour un autre type de pièce, ou sans vaisseau. */
	void Add(FIkkiInfoCard& Info, const UIkkiInventory& Inventory, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);
}
