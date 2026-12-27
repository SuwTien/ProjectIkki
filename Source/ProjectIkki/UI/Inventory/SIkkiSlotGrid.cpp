#include "UI/Inventory/SIkkiSlotGrid.h"

#include "Widgets/Layout/SUniformGridPanel.h"

void SIkkiSlotGrid::Construct(const FArguments& InArgs)
{
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(2.f);
	for (int32 Index = 0; Index < InArgs._Count; ++Index)
	{
		Grid->AddSlot(Index % InArgs._Columns, Index / InArgs._Columns)
		[
			SNew(SIkkiItemSlot)
			.Inventory(InArgs._Inventory)
			.SlotRef(FIkkiSlotRef{ InArgs._Place, Index })
			.AllowSell(InArgs._AllowSell)
			.ChestOpen(InArgs._ChestOpen)
			.CanEquip(InArgs._CanEquip)
			.IsShown(InArgs._IsShown)
			.OnHovered(InArgs._OnHovered)
		];
	}
	ChildSlot[ Grid ];
}
