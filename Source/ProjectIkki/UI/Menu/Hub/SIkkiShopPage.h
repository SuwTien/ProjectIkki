#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UIkkiInventory;
class UIkkiItemCatalog;

/** Page d'une boutique du hub : les objets d'un ou plusieurs types (liste lue dans Data/Objets). Bouton Acheter : le prix est retiré des crédits, l'objet va dans le sac. */
class PROJECTIKKI_API SIkkiShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopPage) : _BackText(FText::FromString(TEXT("Retour au hangar"))) {}
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		/** Pour griser les objets qui ne vont pas à la classe de l'avion. */
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		/** Texte du bouton de sortie (« Fermer » en ville). */
		SLATE_ARGUMENT(FText, BackText)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Affiche la boutique de ce type (index de EIkkiItemType). */
	void ShowType(int32 ItemType);

	/** Affiche les objets de ces types, l'un après l'autre, sous ce titre. */
	void ShowItems(const FString& ShopName, const TArray<EIkkiItemType>& Types);

private:
	TSharedRef<SWidget> MakeItemRow(const FIkkiItemDefinition& Item);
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
