#include "UI/Town/IkkiShopPurchase.h"

#include "Core/IkkiLevelText.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Town/SIkkiShopBrowser.h"

FText IkkiShopPurchase::GetPriceText(const UIkkiInventory* Inventory, const FIkkiItemDefinition& Item)
{
	if (Inventory && !Inventory->HasLevelFor(Item))
	{
		return FText::FromString(FString::Printf(TEXT("Pilote %s requis"), *IkkiLevelText::Make(Item.Level)));
	}
	return SIkkiShopBrowser::MakePrice(Item.Price);
}

FString IkkiShopPurchase::Buy(UIkkiInventory& Inventory, const FIkkiItemDefinition& Item)
{
	switch (Inventory.Buy(Item))
	{
	case UIkkiInventory::EBuyResult::Bought:
		return Item.Name + (Item.Type == EIkkiItemType::Ship
			? TEXT(" achet\u00E9 ! Pour le piloter : touche I, onglet Vaisseaux.") : TEXT(" achet\u00E9, rang\u00E9 dans le sac."));
	case UIkkiInventory::EBuyResult::NotEnoughCredits:
		return TEXT("Pas assez de cr\u00E9dits.");
	case UIkkiInventory::EBuyResult::BagFull:
		return TEXT("Le sac est plein.");
	case UIkkiInventory::EBuyResult::LevelTooLow:
		return TEXT("Ton niveau de pilote est trop bas.");
	}
	return FString();
}
