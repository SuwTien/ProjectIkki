#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;

DECLARE_DELEGATE_OneParam(FIkkiOnOpenShop, int32 /*ItemType : index de EIkkiItemType*/);

/**
 * Hangar du hub : choix de l'armure (qui donne la classe) et équipements à gauche, boutiques à droite, le centre reste libre
 * pour voir le vaisseau (AIkkiShipPreview, placé dans le décor). Décoller et Retour en bas.
 */
class PROJECTIKKI_API SIkkiHangarPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiHangarPage) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_EVENT(FIkkiOnOpenShop, OnOpenShop)
		SLATE_EVENT(FSimpleDelegate, OnLaunch)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeEquipmentList(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeShopList(const FIkkiOnOpenShop& OnOpenShop) const;
};
