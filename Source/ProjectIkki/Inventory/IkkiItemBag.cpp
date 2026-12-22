#include "Inventory/IkkiItemBag.h"

#include "Inventory/IkkiItemCatalog.h"

void FIkkiItemBag::Init(const UIkkiItemCatalog* InCatalog, int32 Size)
{
	Catalog = InCatalog;
	Ids.Init(NAME_None, Size);
	Counts.Init(0, Size);
}

void FIkkiItemBag::Load(const TArray<FName>& SavedIds, const TArray<int32>& SavedCounts)
{
	for (int32 Index = 0; Index < FMath::Min(Ids.Num(), SavedIds.Num()); ++Index)
	{
		const bool bKnown = Catalog.IsValid() && Catalog->Find(SavedIds[Index]);
		Set(Index, bKnown ? SavedIds[Index] : FName(), SavedCounts.IsValidIndex(Index) ? FMath::Max(1, SavedCounts[Index]) : 1);
	}
}

int32 FIkkiItemBag::GetCount(int32 Index) const
{
	return GetId(Index).IsNone() ? 0 : FMath::Max(1, Counts[Index]);
}

void FIkkiItemBag::Set(int32 Index, FName ItemId, int32 Count)
{
	if (Ids.IsValidIndex(Index))
	{
		const bool bEmpty = ItemId.IsNone() || Count <= 0;
		Ids[Index] = bEmpty ? FName() : ItemId;
		Counts[Index] = bEmpty ? 0 : Count;
	}
}

bool FIkkiItemBag::IsStackable(FName ItemId) const
{
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(ItemId) : nullptr;
	return Item && Item->Type == EIkkiItemType::Material;
}

int32 FIkkiItemBag::CountOf(FName ItemId) const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		Total += Ids[Index] == ItemId ? GetCount(Index) : 0;
	}
	return Total;
}

bool FIkkiItemBag::HasRoomFor(FName ItemId, int32 Quantity) const
{
	const bool bStackable = IsStackable(ItemId);
	int32 Room = 0;
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		if (Ids[Index].IsNone())
		{
			Room += bStackable ? MaxStack : 1;
		}
		else if (bStackable && Ids[Index] == ItemId)
		{
			Room += MaxStack - GetCount(Index);
		}
	}
	return Room >= Quantity;
}

int32 FIkkiItemBag::Add(FName ItemId, int32 Quantity)
{
	const bool bStackable = IsStackable(ItemId);
	int32 Left = Quantity;

	// D'abord compléter les piles du même matériau, puis prendre des cases libres.
	for (int32 Index = 0; Index < Ids.Num() && Left > 0 && bStackable; ++Index)
	{
		if (Ids[Index] == ItemId)
		{
			const int32 Added = FMath::Min(Left, MaxStack - GetCount(Index));
			Counts[Index] = GetCount(Index) + Added;
			Left -= Added;
		}
	}
	while (Left > 0)
	{
		const int32 FreeSlot = FindEmpty();
		if (FreeSlot == INDEX_NONE)
		{
			break;
		}
		const int32 Added = bStackable ? FMath::Min(Left, MaxStack) : 1;
		Set(FreeSlot, ItemId, Added);
		Left -= Added;
	}
	return Left;
}

bool FIkkiItemBag::Remove(FName ItemId, int32 Quantity)
{
	if (CountOf(ItemId) < Quantity)
	{
		return false;
	}
	int32 Left = Quantity;
	for (int32 Index = Ids.Num() - 1; Index >= 0 && Left > 0; --Index)
	{
		if (Ids[Index] == ItemId)
		{
			const int32 Taken = FMath::Min(Left, GetCount(Index));
			Set(Index, ItemId, GetCount(Index) - Taken);
			Left -= Taken;
		}
	}
	return true;
}
