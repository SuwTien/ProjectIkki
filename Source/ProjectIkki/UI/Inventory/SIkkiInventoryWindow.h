#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;

/** Fenêtre d'inventaire : équipement monté à gauche (une case par type), sac à cases à droite. */
class PROJECTIKKI_API SIkkiInventoryWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiInventoryWindow) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeEquipment(UIkkiInventory* Inventory) const;
	TSharedRef<SWidget> MakeBag(UIkkiInventory* Inventory) const;
};
