#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiInventory;

/** Fenêtre du coffre commun : le coffre à gauche, le sac du personnage à droite. Glisser ou double-cliquer pour échanger. */
class PROJECTIKKI_API SIkkiChestPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiChestPage) : _Inventory(nullptr) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
