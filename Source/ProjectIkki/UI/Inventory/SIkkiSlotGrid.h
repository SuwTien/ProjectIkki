#pragma once

#include "CoreMinimal.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "Widgets/SCompoundWidget.h"

/** Une grille de cases (SIkkiItemSlot) : le sac, ou le coffre commun. */
class PROJECTIKKI_API SIkkiSlotGrid : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSlotGrid)
		: _Inventory(nullptr), _Place(EIkkiSlotPlace::Bag), _Columns(1), _Count(0), _AllowSell(false), _ChestOpen(false), _CanEquip(true) {}
		SLATE_ARGUMENT(UIkkiInventory*, Inventory)
		SLATE_ARGUMENT(EIkkiSlotPlace, Place)
		SLATE_ARGUMENT(int32, Columns)
		SLATE_ARGUMENT(int32, Count)
		/** Ces réglages sont ceux des cases (voir SIkkiItemSlot). */
		SLATE_ARGUMENT(bool, AllowSell)
		SLATE_ARGUMENT(bool, ChestOpen)
		SLATE_ARGUMENT(bool, CanEquip)
		SLATE_ARGUMENT(TFunction<bool(const FIkkiItemDefinition&)>, IsShown)
		SLATE_EVENT(FIkkiOnSlotHovered, OnHovered)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
