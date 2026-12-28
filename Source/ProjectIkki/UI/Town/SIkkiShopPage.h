#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
class UIkkiItemCatalog;
struct FIkkiItemDefinition;
struct FIkkiTownShop;

/** Boutique d'objets ou de vaisseaux de la ville : tout ce qui est des types de la boutique (Data/Objets) dans un SIkkiItemBrowser, avec le prix et l'achat. */
class PROJECTIKKI_API SIkkiShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopPage) : _Shop(nullptr), _Catalog(nullptr), _Inventory(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** Vrai si le pilote n'a pas le niveau, ou si la pièce ne va pas sur le vaisseau piloté. */
	static bool DoesNotFit(const UIkkiInventory& Inventory, const FIkkiItemDefinition& Item);
	/** Sous l'image : combien on en a, prix et bouton Acheter. */
	TSharedRef<SWidget> MakeFooter(const FIkkiItemDefinition& Item);
	void BuyItem(FName ItemId);

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiInventory> Inventory;
	/** Résultat du dernier achat (« Pas assez de crédits »...). */
	FString LastResult;
};
