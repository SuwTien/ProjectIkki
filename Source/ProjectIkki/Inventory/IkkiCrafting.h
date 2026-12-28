#pragma once

#include "CoreMinimal.h"

class UIkkiInventory;
struct FIkkiItemInstance;
struct FIkkiRecipe;

/** Fabrication à l'atelier : vérifie qu'on a tout, retire ingrédients et crédits, range le résultat dans le sac, parfois avec un préfixe ou un suffixe. */
namespace IkkiCrafting
{
	enum class EResult : uint8 { Crafted, MissingIngredients, NotEnoughCredits, BagFull };

	/** Ce qui empêcherait de fabriquer (Crafted si rien ne manque). Ne change rien. */
	PROJECTIKKI_API EResult Check(const UIkkiInventory& Inventory, const FIkkiRecipe& Recipe);

	/** OutMade : l'exemplaire fabriqué, s'il l'est. */
	PROJECTIKKI_API EResult Craft(UIkkiInventory& Inventory, const FIkkiRecipe& Recipe, FIkkiItemInstance& OutMade);

	/** Seulement le prix (matériaux et crédits), sans regarder la place dans le sac ; sert aussi aux enchantements. */
	PROJECTIKKI_API EResult CheckCost(const UIkkiInventory& Inventory, const FIkkiRecipe& Cost);

	/** Retire matériaux et crédits ; à appeler après CheckCost. */
	PROJECTIKKI_API void Pay(UIkkiInventory& Inventory, const FIkkiRecipe& Cost);
}
