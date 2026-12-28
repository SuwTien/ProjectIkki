#pragma once

#include "CoreMinimal.h"

class UIkkiInventory;
struct FIkkiItemDefinition;

/** Ce que toutes les boutiques à liste disent d'un achat : le prix ou ce qui l'empêche, puis son résultat. */
namespace IkkiShopPurchase
{
	/** Vrai pour un vaisseau déjà acheté : il ne s'achète qu'une fois. */
	PROJECTIKKI_API bool IsOwned(const UIkkiInventory* Inventory, const FIkkiItemDefinition& Item);

	/** Vrai si on peut proposer l'achat : le pilote a le niveau, et ce n'est pas un vaisseau qu'il a déjà. */
	PROJECTIKKI_API bool IsForSale(const UIkkiInventory* Inventory, const FIkkiItemDefinition& Item);

	/** Le prix, « Possédé » pour un vaisseau qu'on a déjà, ou le niveau de pilote qui manque. */
	PROJECTIKKI_API FText GetPriceText(const UIkkiInventory* Inventory, const FIkkiItemDefinition& Item);

	/** Achète l'objet et renvoie la phrase à afficher (« Pas assez de crédits »...). */
	PROJECTIKKI_API FString Buy(UIkkiInventory& Inventory, const FIkkiItemDefinition& Item);
}
