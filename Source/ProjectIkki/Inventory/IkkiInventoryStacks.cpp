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

FIkkiItemInstance UIkkiInventory::GetInstance(const FIkkiSlotRef& Slot) const
{
	if (Slot.IsEquipment())
	{
		return Equipped.IsValidIndex(Slot.Index) ? Equipped[Slot.Index] : FIkkiItemInstance();
	}
	return GetBag(Slot.Place).GetInstance(Slot.Index);
}

void UIkkiInventory::SetBonuses(const FIkkiSlotRef& Slot, const FIkkiItemBonuses& Bonuses)
{
	const FName ItemId = Get(Slot);
	if (!ItemId.IsNone())
	{
		Set(Slot, FIkkiItemInstance(ItemId, Bonuses), GetCount(Slot));
		SaveSlots(Slot, Slot);
	}
}

bool UIkkiInventory::IsEquipped(FName ItemId) const
{
	return Equipped.ContainsByPredicate([ItemId](const FIkkiItemInstance& Part) { return Part.Id == ItemId; });
}

int32 UIkkiInventory::GetCount(const FIkkiSlotRef& Slot) const
{
	return Slot.IsEquipment() ? (Get(Slot).IsNone() ? 0 : 1) : GetBag(Slot.Place).GetCount(Slot.Index);
}

void UIkkiInventory::Set(const FIkkiSlotRef& Slot, const FIkkiItemInstance& Item, int32 Count)
{
	if (Slot.IsEquipment())
	{
		Equipped[Slot.Index] = Item;
	}
	else
	{
		GetBag(Slot.Place).Set(Slot.Index, Item, Count);
	}
}

void UIkkiInventory::SwapSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B)
{
	const FIkkiItemInstance ItemA = GetInstance(A);
	const int32 CountA = GetCount(A);
	Set(A, GetInstance(B), GetCount(B));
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
	const FIkkiItemInstance Moved = GetInstance(From);
	if (From.IsEquipment() || Moved.IsNone())
	{
		return false;
	}
	const FIkkiItemDefinition* Item = GetItem(From);
	if (Item && Item->Type == EIkkiItemType::Ship)
	{
		// Ancienne armure rangée au coffre : elle devient un vaisseau de ce personnage.
		if (!AddItem(Moved))
		{
			return false;
		}
		Set(From, FIkkiItemInstance(), 0);
		SaveSlots(From, From);
		return true;
	}
	FIkkiSlotRef To;
	To.Place = From.Place == EIkkiSlotPlace::Chest ? EIkkiSlotPlace::Bag : EIkkiSlotPlace::Chest;
	const int32 Count = GetCount(From);
	const int32 Left = GetBag(To.Place).Add(Moved, Count);
	if (Left == Count)
	{
		return false; // Plus de place en face.
	}
	Set(From, Moved, Left);
	SaveSlots(From, To);
	return true;
}

int32 UIkkiInventory::CountOf(FName ItemId) const
{
	return Bag.CountOf(ItemId);
}

bool UIkkiInventory::HasRoomFor(FName ItemId, int32 Quantity) const
{
	const FIkkiItemDefinition* Item = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(ItemId);
	return Item && Item->Type == EIkkiItemType::Ship ? true : Bag.HasRoomFor(ItemId, Quantity);
}

bool UIkkiInventory::AddItem(const FIkkiItemInstance& Item, int32 Quantity)
{
	const FIkkiItemDefinition* Definition = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(Item.Id);
	if (!Definition)
	{
		return false;
	}
	if (Definition->Type == EIkkiItemType::Ship)
	{
		FitPartsFromBag(AddShip(Item), *Definition);
		Save();
		OnChanged.Broadcast();
		return true;
	}
	const int32 Left = Bag.Add(Item, Quantity);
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
