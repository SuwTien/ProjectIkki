#include "Inventory/IkkiAffixCards.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiAffixCatalog.h"
#include "Inventory/IkkiInventory.h"

FName IkkiAffixCards::GetCardId(bool bPrefix)
{
	static const FName PrefixCard(TEXT("CARTE_PREFIXE"));
	static const FName SuffixCard(TEXT("CARTE_SUFFIXE"));
	return bPrefix ? PrefixCard : SuffixCard;
}

IkkiAffixCards::EResult IkkiAffixCards::Use(UIkkiInventory& Inventory, const FIkkiSlotRef& Slot, bool bPrefix)
{
	const UIkkiAffixCatalog* Affixes = Inventory.GetGameInstance()->GetSubsystem<UIkkiAffixCatalog>();
	const FIkkiItemDefinition* Item = Inventory.GetItem(Slot);
	FIkkiItemBonuses Bonuses = Inventory.GetInstance(Slot).Bonuses;
	if (!Affixes || !Item || !Affixes->Roll(bPrefix, Item->Type, Bonuses))
	{
		return EResult::NotAllowed;
	}
	if (!Inventory.RemoveItems(GetCardId(bPrefix), 1))
	{
		return EResult::NoCard;
	}
	Inventory.SetBonuses(Slot, Bonuses);
	return EResult::Applied;
}
