#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;

DECLARE_DELEGATE_OneParam(FIkkiOnOpenShop, int32 /*ItemType : index de EIkkiItemType*/);

/**
 * Hangar du hub : classe (donnée par l'armure) et équipements à gauche, boutiques à droite, le centre reste libre
 * pour voir le vaisseau (AIkkiShipPreview, placé dans le décor). Inventaire (I ou bouton) : la fenêtre à cases s'ouvre
 * au centre ; c'est le seul endroit où l'on change d'armure. Décoller et Retour en bas.
 */
class PROJECTIKKI_API SIkkiHangarPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiHangarPage) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FIkkiOnOpenShop, OnOpenShop)
		SLATE_EVENT(FSimpleDelegate, OnOpenWorkshop)
		SLATE_EVENT(FSimpleDelegate, OnOpenSell)
		SLATE_EVENT(FSimpleDelegate, OnLaunch)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void ToggleInventory() { bInventoryOpen = !bInventoryOpen; }
	EVisibility GetInventoryVisibility() const { return bInventoryOpen ? EVisibility::Visible : EVisibility::Collapsed; }
	TSharedRef<SWidget> MakeClassText(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeEquipmentList(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeShopList(const FIkkiOnOpenShop& OnOpenShop) const;

	bool bInventoryOpen = false;
};
