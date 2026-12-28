// Suite de UIkkiInventory : vente et récupération des objets vendus (boutique Vendre).
#include "Inventory/IkkiInventory.h"

#include "Inventory/IkkiItemCatalog.h"

int32 UIkkiInventory::GetSellPrice(const FIkkiItemDefinition& Item)
{
	return FMath::Max(1, FMath::FloorToInt(Item.Price * SellPriceFraction));
}

int32 UIkkiInventory::SellOne(const FIkkiSlotRef& Slot)
{
	const FIkkiItemDefinition* Item = Slot.Place != EIkkiSlotPlace::Bag ? nullptr : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(Get(Slot));
	if (!Item)
	{
		return 0;
	}
	const int32 Gain = GetSellPrice(*Item);
	const FIkkiItemInstance Sold = GetInstance(Slot);
	Set(Slot, Sold, GetCount(Slot) - 1); // 0 = case vidée.
	Credits += Gain;
	SoldItems.Insert({ Sold, Gain }, 0);
	if (SoldItems.Num() > MaxSoldItems)
	{
		SoldItems.SetNum(MaxSoldItems);
	}
	Save();
	OnChanged.Broadcast();
	return Gain;
}

UIkkiInventory::EBuyResult UIkkiInventory::BuyBack(int32 SoldIndex)
{
	if (!SoldItems.IsValidIndex(SoldIndex))
	{
		return EBuyResult::BagFull;
	}
	const FSoldItem Sold = SoldItems[SoldIndex];
	if (Credits < Sold.Price)
	{
		return EBuyResult::NotEnoughCredits;
	}
	if (!HasRoomFor(Sold.Item.Id, 1))
	{
		return EBuyResult::BagFull;
	}
	SoldItems.RemoveAt(SoldIndex);
	Credits -= Sold.Price;
	AddItem(Sold.Item); // Enregistre et prévient.
	return EBuyResult::Bought;
}
