#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
class UIkkiItemCatalog;

/**
 * Boutique Vendre du hub : l'inventaire à gauche (clic droit sur le sac = vendre un exemplaire, moitié prix),
 * les objets vendus à droite, récupérables au prix de vente tant qu'on n'a pas quitté le jeu.
 */
class PROJECTIKKI_API SIkkiSellPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSellPage) : _BackText(FText::FromString(TEXT("Retour au hangar"))) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		/** Texte du bouton de sortie (« Fermer » en ville). */
		SLATE_ARGUMENT(FText, BackText)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeSoldList();
	FText GetSoldText(int32 SoldIndex) const;
	EVisibility GetSoldVisibility(int32 SoldIndex) const;
	void BuyBack(int32 SoldIndex);

	TWeakObjectPtr<UIkkiInventory> Inventory;
	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	FString LastResult;
};
