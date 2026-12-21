#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UIkkiInventory;
class UIkkiItemCatalog;

/** Page d'une boutique du hub : les objets d'un type (liste lue dans Data/Objets). Bouton Acheter : le prix est retiré des crédits, l'objet va dans le sac. */
class PROJECTIKKI_API SIkkiShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopPage) {}
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		/** Pour griser les objets qui ne vont pas à la classe de l'avion. */
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Affiche la boutique de ce type (index de EIkkiItemType). */
	void ShowType(int32 ItemType);

private:
	FText GetTitle() const { return Title; }
	FText GetStatusText() const;
	void BuyItem(FName ItemId);

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TWeakObjectPtr<UIkkiInventory> Inventory;
	TSharedPtr<SVerticalBox> ItemList;
	FText Title;
	/** Résultat du dernier achat (« Pas assez de crédits »...). */
	FString LastResult;
};
