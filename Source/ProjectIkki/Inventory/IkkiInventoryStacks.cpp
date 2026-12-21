#include "Inventory/IkkiInventory.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemCatalog.h"

// UIkkiInventory, suite : nombre d'objets par case, piles de matériaux, ajout et retrait dans le sac.

bool UIkkiInventory::IsStackable(FName ItemId) const
{
	const FIkkiItemDefinition* Item = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(ItemId);
	return Item && Item->Type == EIkkiItemType::Material;
}

int32 UIkkiInventory::GetCount(const FIkkiSlotRef& Slot) const
{
	if (Get(Slot).IsNone())
	{
		return 0;
	}
	return Slot.bEquipment ? 1 : FMath::Max(1, BagCounts[Slot.Index]);
}

void UIkkiInventory::SetCount(const FIkkiSlotRef& Slot, int32 Count)
{
	if (Slot.bEquipment || !BagCounts.IsValidIndex(Slot.Index))
	{
		return;
	}
	BagCounts[Slot.Index] = Count;
	if (Count <= 0)
	{
		Bag[Slot.Index] = NAME_None;
		BagCounts[Slot.Index] = 0;
	}
}

void UIkkiInventory::SwapSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B)
{
	const int32 CountA = GetCount(A);
	const int32 CountB = GetCount(B);
	Swap(At(A), At(B));
	SetCount(A, CountB);
	SetCount(B, CountA);
}

int32 UIkkiInventory::CountOf(FName ItemId) const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < BagSize; ++Index)
	{
		Total += Bag[Index] == ItemId ? GetCount({ false, Index }) : 0;
	}
	return Total;
}

bool UIkkiInventory::HasRoomFor(FName ItemId, int32 Quantity) const
{
	const bool bStackable = IsStackable(ItemId);
	int32 Room = 0;
	for (int32 Index = 0; Index < BagSize; ++Index)
	{
		if (Bag[Index].IsNone())
		{
			Room += bStackable ? MaxStack : 1;
		}
		else if (bStackable && Bag[Index] == ItemId)
		{
			Room += MaxStack - GetCount({ false, Index });
		}
	}
	return Room >= Quantity;
}

bool UIkkiInventory::AddItem(FName ItemId, int32 Quantity)
{
	if (!GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(ItemId))
	{
		return false;
	}
	const bool bStackable = IsStackable(ItemId);
	int32 Left = Quantity;

	// D'abord compléter les piles du même matériau, puis prendre des cases libres.
	for (int32 Index = 0; Index < BagSize && Left > 0 && bStackable; ++Index)
	{
		if (Bag[Index] == ItemId)
		{
			const int32 Added = FMath::Min(Left, MaxStack - GetCount({ false, Index }));
			BagCounts[Index] = GetCount({ false, Index }) + Added;
			Left -= Added;
		}
	}
	while (Left > 0)
	{
		const int32 FreeSlot = FindEmptyBagSlot();
		if (FreeSlot == INDEX_NONE)
		{
			break;
		}
		const int32 Added = bStackable ? FMath::Min(Left, MaxStack) : 1;
		Bag[FreeSlot] = ItemId;
		BagCounts[FreeSlot] = Added;
		Left -= Added;
	}
	Save();
	OnChanged.Broadcast();
	return Left == 0;
}

bool UIkkiInventory::RemoveItems(FName ItemId, int32 Quantity)
{
	if (CountOf(ItemId) < Quantity)
	{
		return false;
	}
	int32 Left = Quantity;
	for (int32 Index = BagSize - 1; Index >= 0 && Left > 0; --Index)
	{
		if (Bag[Index] == ItemId)
		{
			const int32 Taken = FMath::Min(Left, GetCount({ false, Index }));
			SetCount({ false, Index }, GetCount({ false, Index }) - Taken);
			Left -= Taken;
		}
	}
	Save();
	OnChanged.Broadcast();
	return true;
}
