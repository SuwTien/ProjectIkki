#pragma once

#include "CoreMinimal.h"
#include "Progression/IkkiBonusStats.h"

class UIkkiInventory;
struct FIkkiSlotRef;

/** Enchanter un exemplaire du sac ou de l'avion : vérifie, fait payer, tire au sort, ajoute un niveau (ou en retire). Règles : UIkkiEnchantRules. */
namespace IkkiEnchanting
{
	enum class EResult : uint8 { Success, Failed, MissingIngredients, NotEnoughCredits, MaxLevel, NotAllowed };

	/** Ce qui empêcherait d'essayer (Success si rien ne manque). Ne change rien. */
	PROJECTIKKI_API EResult Check(const UIkkiInventory& Inventory, const FIkkiSlotRef& Slot, EIkkiBonusStat Stat);

	/** Essaie d'ajouter un niveau dans cette stat ; crédits et matériaux sont dépensés même si c'est raté. */
	PROJECTIKKI_API EResult Enchant(UIkkiInventory& Inventory, const FIkkiSlotRef& Slot, EIkkiBonusStat Stat);
}
