#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;

/** Inventaire de la boutique Vendre : pièces du vaisseau piloté à gauche (une case par type), sac à droite, clic droit = vendre. */
class PROJECTIKKI_API SIkkiInventoryWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiInventoryWindow) : _Inventory(nullptr) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	static TSharedRef<SWidget> MakeEquipment(UIkkiInventory* Inventory);
};
