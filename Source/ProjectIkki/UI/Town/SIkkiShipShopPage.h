#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
class UIkkiItemCatalog;
struct FIkkiItemDefinition;
struct FIkkiTownShop;

/** Boutique de vaisseaux, en grande fenêtre : tous les vaisseaux du jeu dans un SIkkiShipBrowser, avec le prix et l'achat. */
class PROJECTIKKI_API SIkkiShipShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipShopPage) : _Shop(nullptr), _Catalog(nullptr), _Inventory(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** Sous l'image : exemplaires possédés, prix et bouton Acheter. */
	TSharedRef<SWidget> MakeFooter(const FIkkiItemDefinition& Ship);
	void BuyShip(FName ShipId);

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiInventory> Inventory;
	/** Résultat du dernier achat (« Pas assez de crédits »...). */
	FString LastResult;
};
