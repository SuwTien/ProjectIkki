#include "Inventory/IkkiItemBonusMath.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiAffixCatalog.h"
#include "Inventory/IkkiEnchantRules.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	/** Stats qui restent à l'arme qui les porte. */
	bool IsWeaponBonus(EIkkiBonusStat Stat)
	{
		return Stat == EIkkiBonusStat::Attack || Stat == EIkkiBonusStat::Precision || Stat == EIkkiBonusStat::FireRate
			|| Stat == EIkkiBonusStat::Angle || Stat == EIkkiBonusStat::Range;
	}

	FIkkiBonusTotals SumEnchants(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
	{
		FIkkiBonusTotals Totals;
		const UIkkiEnchantRules* Rules = GameInstance.GetSubsystem<UIkkiEnchantRules>();
		for (const FName StatId : Bonuses.Enchants)
		{
			const TOptional<EIkkiBonusStat> Stat = IkkiBonusStats::Find(StatId.ToString());
			const FIkkiEnchantChoice* Choice = Rules && Stat.IsSet() ? Rules->FindChoice(Item.Type, Stat.GetValue()) : nullptr;
			if (Choice)
			{
				Totals.Add(Choice->Stat, Choice->GetGain(Item.Level));
			}
		}
		return Totals;
	}

	/** Appelle Visit(affixe, tirage) pour le préfixe puis le suffixe, s'ils existent encore. */
	template <typename TVisit>
	void ForEachAffix(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses, TVisit Visit)
	{
		const UIkkiAffixCatalog* Catalog = GameInstance.GetSubsystem<UIkkiAffixCatalog>();
		if (const FIkkiAffix* Prefix = Catalog ? Catalog->Find(Bonuses.Prefix, true, Item.Type) : nullptr)
		{
			Visit(*Prefix, Bonuses.PrefixRoll);
		}
		if (const FIkkiAffix* Suffix = Catalog ? Catalog->Find(Bonuses.Suffix, false, Item.Type) : nullptr)
		{
			Visit(*Suffix, Bonuses.SuffixRoll);
		}
	}
}

FIkkiBonusTotals IkkiItemBonusMath::Sum(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
{
	FIkkiBonusTotals Totals = SumEnchants(GameInstance, Item, Bonuses);
	ForEachAffix(GameInstance, Item, Bonuses, [&Totals, &Item](const FIkkiAffix& Affix, uint8 Roll)
	{
		for (const FIkkiAffixGain& Gain : Affix.Gains)
		{
			Totals.Add(Gain.Stat, Gain.GetValue(Item.Level, Roll));
		}
	});
	return Totals;
}

FIkkiEquipmentBonuses IkkiItemBonusMath::SumEquipment(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped)
{
	FIkkiEquipmentBonuses Result;
	const UIkkiItemCatalog* Catalog = GameInstance.GetSubsystem<UIkkiItemCatalog>();
	for (const FIkkiItemInstance& Part : Equipped)
	{
		const FIkkiItemDefinition* Item = Catalog && !Part.Bonuses.IsEmpty() ? Catalog->Find(Part.Id) : nullptr;
		if (!Item)
		{
			continue;
		}
		const FIkkiBonusTotals Totals = Sum(GameInstance, *Item, Part.Bonuses);
		for (int32 Index = 0; Index < IkkiBonusStatCount; ++Index)
		{
			const EIkkiBonusStat Stat = static_cast<EIkkiBonusStat>(Index);
			FIkkiBonusTotals& Target = !IsWeaponBonus(Stat) ? Result.Aircraft
				: Item->Type == EIkkiItemType::Cannon ? Result.Cannon
				: Item->Type == EIkkiItemType::Missile ? Result.Missile : Result.Aircraft;
			Target.Add(Stat, Totals.Get(Stat));
		}
	}
	return Result;
}

FString IkkiItemBonusMath::MakeName(const UGameInstance* GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
{
	FString Name = Item.Name;
	if (GameInstance)
	{
		ForEachAffix(*GameInstance, Item, Bonuses, [&Name](const FIkkiAffix& Affix, uint8) { Name += TEXT(" ") + Affix.Name; });
	}
	return Bonuses.Enchants.IsEmpty() ? Name : FString::Printf(TEXT("%s +%d"), *Name, Bonuses.Enchants.Num());
}

TArray<FIkkiBonusLine> IkkiItemBonusMath::MakeLines(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
{
	TArray<FIkkiBonusLine> Lines;
	const UIkkiProgressionRules* Rules = GameInstance.GetSubsystem<UIkkiProgressionRules>();
	if (!Rules)
	{
		return Lines;
	}
	auto AddLine = [&Lines, Rules](EIkkiBonusStat Stat, const FString& Source, float Value)
	{
		Lines.Add({ FString::Printf(TEXT("%s (%s)"), *IkkiBonusStats::GetName(Stat, *Rules), *Source), IkkiBonusStats::MakeValueText(Stat, Value, *Rules) });
	};
	ForEachAffix(GameInstance, Item, Bonuses, [&AddLine, &Item](const FIkkiAffix& Affix, uint8 Roll)
	{
		for (const FIkkiAffixGain& Gain : Affix.Gains)
		{
			AddLine(Gain.Stat, Affix.Name, Gain.GetValue(Item.Level, Roll));
		}
	});
	const FIkkiBonusTotals Enchants = SumEnchants(GameInstance, Item, Bonuses);
	for (int32 Index = 0; Index < IkkiBonusStatCount; ++Index)
	{
		if (Enchants.Values[Index] > 0.f)
		{
			AddLine(static_cast<EIkkiBonusStat>(Index), TEXT("enchantement"), Enchants.Values[Index]);
		}
	}
	return Lines;
}

FIkkiItemBonuses IkkiItemBonusMath::Validate(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Requested)
{
	FIkkiItemBonuses Checked;
	const UIkkiAffixCatalog* Affixes = GameInstance.GetSubsystem<UIkkiAffixCatalog>();
	const UIkkiEnchantRules* Rules = GameInstance.GetSubsystem<UIkkiEnchantRules>();
	if (Affixes && Affixes->Find(Requested.Prefix, true, Item.Type))
	{
		Checked.Prefix = Requested.Prefix;
		Checked.PrefixRoll = Requested.PrefixRoll; // Un tirage au-dessus de 100 compte 100 (FIkkiAffixGain::GetValue).
	}
	if (Affixes && Affixes->Find(Requested.Suffix, false, Item.Type))
	{
		Checked.Suffix = Requested.Suffix;
		Checked.SuffixRoll = Requested.SuffixRoll;
	}
	for (int32 Index = 0; Rules && Index < FMath::Min(Requested.Enchants.Num(), Rules->GetMaxLevel()); ++Index)
	{
		const TOptional<EIkkiBonusStat> Stat = IkkiBonusStats::Find(Requested.Enchants[Index].ToString());
		if (Stat.IsSet() && Rules->FindChoice(Item.Type, Stat.GetValue()))
		{
			Checked.Enchants.Add(Requested.Enchants[Index]);
		}
	}
	return Checked;
}
