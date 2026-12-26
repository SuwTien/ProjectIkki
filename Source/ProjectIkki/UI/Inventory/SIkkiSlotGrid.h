#pragma once

#include "CoreMinimal.h"
#include "Inventory/IkkiInventory.h"
#include "Widgets/SCompoundWidget.h"

/** Une grille de cases (SIkkiItemSlot) : le sac, ou le coffre commun. */
class PROJECTIKKI_API SIkkiSlotGrid : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSlotGrid)
		: _Inventory(nullptr), _Place(EIkkiSlotPlace::Bag), _Columns(1), _Count(0), _ArmorChange(false), _AllowSell(false), _ChestOpen(false) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(EIkkiSlotPlace, Place)
		SLATE_ARGUMENT(int32, Columns)
		SLATE_ARGUMENT(int32, Count)
		/** Ces trois réglages sont ceux des cases (voir SIkkiItemSlot). */
		SLATE_ARGUMENT(bool, ArmorChange)
		SLATE_ARGUMENT(bool, AllowSell)
		SLATE_ARGUMENT(bool, ChestOpen)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
