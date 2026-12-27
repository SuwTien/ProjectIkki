#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiShopBrowser;
class UIkkiInventory;
class UIkkiItemCatalog;
struct FIkkiItemDefinition;
struct FIkkiTownShop;

/** Boutique d'objets de la ville : les objets des types de la boutique (Data/Objets) en cartes ; le détail compare avec ce qui est monté. */
class PROJECTIKKI_API SIkkiShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopPage) : _Shop(nullptr), _Catalog(nullptr), _Inventory(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		/** Pour éteindre les objets qui ne vont pas à la classe de l'avion. */
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void AddItemCard(const FIkkiItemDefinition& Item);
	/** Vrai si l'objet ne va pas sur le vaisseau piloté ; pour un vaisseau, si sa classe n'a pas le niveau. */
	bool DoesNotFit(FName ItemId) const;
	/** Bas de la carte et du détail : le prix, ou pourquoi un vaisseau ne s'achète pas. */
	FText GetPriceText(FName ItemId) const;
	/** Sous la description : l'effet de l'objet, celui de l'objet monté à sa place, et combien on en a. */
	TSharedRef<SWidget> MakeComparison(const FIkkiItemDefinition& Item) const;
	void SelectItem(FName ItemId);
	void BuyItem(FName ItemId);

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SIkkiShopBrowser> Browser;
	FName SelectedId;
	/** Résultat du dernier achat (« Pas assez de crédits »...). */
	FString LastResult;
};
