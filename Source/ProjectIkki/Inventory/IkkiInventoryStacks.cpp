#include "Inventory/IkkiInventory.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiChest.h"
#include "Inventory/IkkiItemCatalog.h"

// UIkkiInventory, suite : contenu des cases (sac, équipement, coffre commun), ajout et retrait dans le sac.

FIkkiItemBag& UIkkiInventory::GetBag(EIkkiSlotPlace Place)
{
	return Place == EIkkiSlotPlace::Chest ? GetGameInstance()->GetSubsystem<UIkkiChest>()->GetBag() : Bag;
}

const FIkkiItemBag& UIkkiInventory::GetBag(EIkkiSlotPlace Place) const
{
	return const_cast<UIkkiInventory*>(this)->GetBag(Place);
}

bool UIkkiInventory::IsValidSlot(const FIkkiSlotRef& Slot) const
{
	return Slot.IsEquipment() ? Equipped.IsValidIndex(Slot.Index) : GetBag(Slot.Place).IsValidIndex(Slot.Index);
}

FName UIkkiInventory::Get(const FIkkiSlotRef& Slot) const
{
	if (Slot.IsEquipment())
	{
		return Equipped.IsValidIndex(Slot.Index) ? Equipped[Slot.Index] : NAME_None;
	}
	return GetBag(Slot.Place).GetId(Slot.Index);
}

int32 UIkkiInventory::GetCount(const FIkkiSlotRef& Slot) const
{
	return Slot.IsEquipment() ? (Get(Slot).IsNone() ? 0 : 1) : GetBag(Slot.Place).GetCount(Slot.Index);
}

void UIkkiInventory::Set(const FIkkiSlotRef& Slot, FName ItemId, int32 Count)
{
	if (Slot.IsEquipment())
	{
		Equipped[Slot.Index] = ItemId;
	}
	else
	{
		GetBag(Slot.Place).Set(Slot.Index, ItemId, Count);
	}
}

void UIkkiInventory::SwapSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B)
{
	const FName ItemA = Get(A);
	const int32 CountA = GetCount(A);
	Set(A, Get(B), GetCount(B));
	Set(B, ItemA, CountA);
}

void UIkkiInventory::SaveSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B)
{
	if (A.Place == EIkkiSlotPlace::Chest || B.Place == EIkkiSlotPlace::Chest)
	{
		GetGameInstance()->GetSubsystem<UIkkiChest>()->Save();
	}
	Save();
	OnChanged.Broadcast();
}

bool UIkkiInventory::Transfer(const FIkkiSlotRef& From)
{
	const FName ItemId = Get(From);
	if (From.IsEquipment() || ItemId.IsNone())
	{
		return false;
	}
	FIkkiSlotRef To;
	To.Place = From.Place == EIkkiSlotPlace::Chest ? EIkkiSlotPlace::Bag : EIkkiSlotPlace::Chest;
	const int32 Count = GetCount(From);
	const int32 Left = GetBag(To.Place).Add(ItemId, Count);
	if (Left == Count)
	{
		return false; // Plus de place en face.
	}
	Set(From, ItemId, Left);
	SaveSlots(From, To);
	return true;
}

int32 UIkkiInventory::CountOf(FName ItemId) const
{
	return Bag.CountOf(ItemId);
}

bool UIkkiInventory::HasRoomFor(FName ItemId, int32 Quantity) const
{
	return Bag.HasRoomFor(ItemId, Quantity);
}

bool UIkkiInventory::AddItem(FName ItemId, int32 Quantity)
{
	if (!GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(ItemId))
	{
		return false;
	}
	const int32 Left = Bag.Add(ItemId, Quantity);
	Save();
	OnChanged.Broadcast();
	return Left == 0;
}

bool UIkkiInventory::RemoveItems(FName ItemId, int32 Quantity)
{
	if (!Bag.Remove(ItemId, Quantity))
	{
		return false;
	}
	Save();
	OnChanged.Broadcast();
	return true;
}
