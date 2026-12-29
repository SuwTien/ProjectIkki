#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/SIkkiStatBars.h"

class UIkkiInventory;
struct FIkkiSlotRef;

/** Panneau de droite de l'Enchanteur : les stats d'une pièce, leur bonus à côté, et ce qu'un niveau de plus donnerait. */
namespace IkkiEnchantStats
{
	/** Vide si la case est vide. */
	FIkkiStatBarSheet Make(const UIkkiInventory& Inventory, const FIkkiSlotRef& Slot);
}
