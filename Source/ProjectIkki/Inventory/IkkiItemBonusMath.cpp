#include "Inventory/IkkiItemBonusMath.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiAffixCatalog.h"
#include "Inventory/IkkiEnchantRules.h"
#include "Inventory/IkkiItemCatalog.h"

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

FIkkiBonusParts IkkiItemBonusMath::Split(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
{
	FIkkiBonusParts Parts;
	Parts.Enchants = SumEnchants(GameInstance, Item, Bonuses);
	ForEachAffix(GameInstance, Item, Bonuses, [&Parts, &Item](const FIkkiAffix& Affix, uint8 Roll)
	{
		(Affix.bPrefix ? Parts.PrefixName : Parts.SuffixName) = Affix.Name;
		for (const FIkkiAffixGain& Gain : Affix.Gains)
		{
			(Affix.bPrefix ? Parts.Prefix : Parts.Suffix).Add(Gain.Stat, Gain.GetValue(Item.Level, Roll));
		}
	});
	return Parts;
}

FIkkiBonusTotals IkkiItemBonusMath::Sum(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
{
	const FIkkiBonusParts Parts = Split(GameInstance, Item, Bonuses);
	FIkkiBonusTotals Totals = Parts.Enchants;
	for (int32 Index = 0; Index < IkkiBonusStatCount; ++Index)
	{
		Totals.Values[Index] += Parts.Prefix.Values[Index] + Parts.Suffix.Values[Index];
	}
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
	// Le niveau d'enchantement juste après le nom, puis le préfixe et le suffixe (Ced).
	FString Name = Bonuses.Enchants.IsEmpty() ? Item.Name : FString::Printf(TEXT("%s +%d"), *Item.Name, Bonuses.Enchants.Num());
	if (GameInstance)
	{
		ForEachAffix(*GameInstance, Item, Bonuses, [&Name](const FIkkiAffix& Affix, uint8) { Name += TEXT(" ") + Affix.Name; });
	}
	return Name;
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
