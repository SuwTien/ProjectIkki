#pragma once

#include "CoreMinimal.h"

class UIkkiInventory;
struct FIkkiItemDefinition;

/** Ce que toutes les boutiques à liste disent d'un achat : le prix ou ce qui l'empêche, puis son résultat. */
namespace IkkiShopPurchase
{
	/** Le prix, ou le niveau de pilote qui manque. */
	PROJECTIKKI_API FText GetPriceText(const UIkkiInventory* Inventory, const FIkkiItemDefinition& Item);

	/** Achète l'objet et renvoie la phrase à afficher (« Pas assez de crédits »...). */
	PROJECTIKKI_API FString Buy(UIkkiInventory& Inventory, const FIkkiItemDefinition& Item);
}
