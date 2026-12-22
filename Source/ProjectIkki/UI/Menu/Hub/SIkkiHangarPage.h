#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiAircraftWindow;
class UIkkiInventory;

DECLARE_DELEGATE_OneParam(FIkkiOnOpenShop, int32 /*ItemType : index de EIkkiItemType*/);

/**
 * Hangar du hub : classe (donnée par l'armure) et équipements à gauche, boutiques à droite, le centre reste libre
 * pour voir le vaisseau (AIkkiShipPreview, placé dans le décor). I, K ou les boutons : la fenêtre de l'avion
 * (la même qu'en vol, en onglets) s'ouvre au centre ; c'est le seul endroit où l'on change d'armure et rend ses points. Décoller et Retour en bas.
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
	/** Fenêtre de l'avion au centre (onglets) : ouvre cet onglet, ou ferme si c'est déjà lui. */
	void ToggleTab(int32 Tab);
	TSharedRef<SWidget> MakeClassText(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeEquipmentList(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeShopList(const FIkkiOnOpenShop& OnOpenShop) const;

	bool bWindowOpen = false;
	TSharedPtr<SIkkiAircraftWindow> AircraftWindow;
};
