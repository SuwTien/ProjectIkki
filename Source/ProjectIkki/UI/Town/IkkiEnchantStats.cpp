#include "UI/Town/IkkiEnchantStats.h"

#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiEnchantRules.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	/** Une stat que la fiche de la pièce ne montre pas : celle du vaisseau, sinon zéro. */
	FString MakeEnchantBaseText(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, EIkkiBonusStat Stat, const UIkkiProgressionRules& Rules)
	{
		const int32 Index = static_cast<int32>(Stat);
		const float Base = Item.Type == EIkkiItemType::Ship && Index < IkkiStatCount
			? GameInstance.GetSubsystem<UIkkiShipSheets>()->Get(Item.Id).GetBase(static_cast<EIkkiStat>(Index)) : 0.f;
		return IkkiNumberText::WithUnit(IkkiNumberText::Make(Base), IkkiBonusStats::GetUnit(Stat, Rules));
	}
}

FIkkiStatBarSheet IkkiEnchantStats::Make(const UIkkiInventory& Inventory, const FIkkiSlotRef& Slot)
{
	FIkkiStatBarSheet Sheet;
	const FIkkiItemDefinition* Item = Inventory.GetItem(Slot);
	if (!Item)
	{
		return Sheet;
	}
	const UGameInstance& GameInstance = *Inventory.GetGameInstance();
	const UIkkiProgressionRules& Rules = *GameInstance.GetSubsystem<UIkkiProgressionRules>();
	const FIkkiItemBonuses Bonuses = Inventory.GetInstance(Slot).Bonuses;
	const FIkkiBonusTotals Totals = IkkiItemBonusMath::Sum(GameInstance, *Item, Bonuses);

	Sheet.Title = TEXT("Stats de cette pi\u00E8ce");
	Sheet.Caption = TEXT("En vert : pr\u00E9fixe, suffixe et enchantements additionn\u00E9s");
	Sheet.ValueTitle = TEXT("Base");
	Sheet.ExtraTitle = TEXT("Par niveau");
	const TArray<FIkkiItemEffect> Effects = IkkiItemEffects::GetEffects(*Item);
	auto AddBar = [&](EIkkiBonusStat Stat) -> FIkkiStatBar&
	{
		FIkkiStatBar& Bar = Sheet.Bars.AddDefaulted_GetRef();
		const FIkkiItemEffect* Improved = IkkiItemEffects::FindImproved(Effects, Stat);
		Bar.Name = Improved && Improved->Column.IsEmpty() ? Improved->Name : IkkiBonusStats::GetName(Stat, Rules);
		Bar.Text = Improved ? Improved->GetValueText() : MakeEnchantBaseText(GameInstance, *Item, Stat, Rules);
		Bar.Bonus = IkkiBonusStats::MakeBonusText(Stat, Totals, Rules);
		return Bar;
	};
	const TArray<FIkkiEnchantChoice>& Choices = GameInstance.GetSubsystem<UIkkiEnchantRules>()->GetChoices(Item->Type);
	for (const FIkkiEnchantChoice& Choice : Choices)
	{
		AddBar(Choice.Stat).Extra = IkkiBonusStats::MakeValueText(Choice.Stat, Choice.GetGain(Item->Level), Rules);
	}
	// Ce qu'un préfixe ou un suffixe améliore sans qu'on puisse l'enchanter (Flux d'un vaisseau).
	for (int32 Index = 0; Index < IkkiBonusStatCount; ++Index)
	{
		const EIkkiBonusStat Stat = static_cast<EIkkiBonusStat>(Index);
		if (!FMath::IsNearlyZero(Totals.Get(Stat)) && !Choices.ContainsByPredicate([Stat](const FIkkiEnchantChoice& Choice) { return Choice.Stat == Stat; }))
		{
			AddBar(Stat);
		}
	}
	return Sheet;
}
