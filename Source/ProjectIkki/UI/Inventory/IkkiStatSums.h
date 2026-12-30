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
	/**
	 * Remplit aussi, à côté des stats de la pièce, leur valeur réelle et le bonus total (« 120 (138) (+15 %) »), en rouge si l'avion y perd.
	 * Comme si cet exemplaire était monté sur l'avion piloté. Un moteur ou un radar n'a que les valeurs réelles, pas d'addition. N'ajoute rien sans vaisseau.
	 */
	void Add(FIkkiInfoCard& Info, const UIkkiInventory& Inventory, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses);
}
