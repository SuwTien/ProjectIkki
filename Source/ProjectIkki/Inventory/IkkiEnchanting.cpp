#include "Inventory/IkkiEnchanting.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiCrafting.h"
#include "Inventory/IkkiEnchantRules.h"
#include "Inventory/IkkiInventory.h"

IkkiEnchanting::EResult IkkiEnchanting::Check(const UIkkiInventory& Inventory, const FIkkiSlotRef& Slot, EIkkiBonusStat Stat)
{
	const UIkkiEnchantRules* Rules = Inventory.GetGameInstance()->GetSubsystem<UIkkiEnchantRules>();
	const FIkkiItemDefinition* Item = Inventory.GetItem(Slot);
	if (!Rules || !Item || !Rules->FindChoice(Item->Type, Stat))
	{
		return EResult::NotAllowed;
	}
	const FIkkiEnchantLevel* Next = Rules->GetLevel(Inventory.GetInstance(Slot).Bonuses.Enchants.Num() + 1);
	if (!Next)
	{
		return EResult::MaxLevel;
	}
	switch (IkkiCrafting::CheckCost(Inventory, Next->Cost))
	{
	case IkkiCrafting::EResult::MissingIngredients: return EResult::MissingIngredients;
	case IkkiCrafting::EResult::NotEnoughCredits: return EResult::NotEnoughCredits;
	default: return EResult::Success;
	}
}

IkkiEnchanting::EResult IkkiEnchanting::Enchant(UIkkiInventory& Inventory, const FIkkiSlotRef& Slot, EIkkiBonusStat Stat)
{
	const EResult Problem = Check(Inventory, Slot, Stat);
	if (Problem != EResult::Success)
	{
		return Problem;
	}
	FIkkiItemBonuses Bonuses = Inventory.GetInstance(Slot).Bonuses;
	const FIkkiEnchantLevel& Next = *Inventory.GetGameInstance()->GetSubsystem<UIkkiEnchantRules>()->GetLevel(Bonuses.Enchants.Num() + 1);
	const bool bSuccess = FMath::FRandRange(0.f, 100.f) < Next.Chance || Next.Chance >= 100.f;
	if (bSuccess)
	{
		Bonuses.Enchants.Add(FName(IkkiBonusStats::GetId(Stat)));
	}
	else
	{
		// Les derniers niveaux posés partent les premiers.
		Bonuses.Enchants.SetNum(FMath::Max(0, Bonuses.Enchants.Num() - Next.LevelsLost));
	}
	IkkiCrafting::Pay(Inventory, Next.Cost);
	Inventory.SetBonuses(Slot, Bonuses);
	return bSuccess ? EResult::Success : EResult::Failed;
}
