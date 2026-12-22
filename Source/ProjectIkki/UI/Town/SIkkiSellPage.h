#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;
class UIkkiItemCatalog;

/**
 * Boutique Vendre de la ville : l'inventaire à gauche (clic droit sur le sac = vendre un exemplaire, moitié prix),
 * les objets vendus à droite, récupérables au prix de vente tant qu'on n'a pas quitté le jeu.
 */
class PROJECTIKKI_API SIkkiSellPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSellPage) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(UIkkiItemCatalog*, Catalog)
		SLATE_EVENT(FSimpleDelegate, OnClose)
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
