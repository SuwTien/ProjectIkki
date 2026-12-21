#pragma once

#include "CoreMinimal.h"

class UIkkiInventory;
struct FIkkiRecipe;

/** Fabrication à l'atelier : vérifie qu'on a tout, retire ingrédients et crédits, range le résultat dans le sac. */
namespace IkkiCrafting
{
	enum class EResult : uint8 { Crafted, MissingIngredients, NotEnoughCredits, BagFull };

	/** Ce qui empêcherait de fabriquer (Crafted si rien ne manque). Ne change rien. */
	PROJECTIKKI_API EResult Check(const UIkkiInventory& Inventory, const FIkkiRecipe& Recipe);

	PROJECTIKKI_API EResult Craft(UIkkiInventory& Inventory, const FIkkiRecipe& Recipe);
}
