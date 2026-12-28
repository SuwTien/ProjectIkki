#include "Inventory/IkkiAffixCatalog.h"

#include "Core/IkkiCsv.h"
#include "Inventory/IkkiItemCatalog.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiAffixes, Log, All);

namespace
{
	/** Colonnes de Affixes.csv et de ChancesAffixes.csv. */
	enum EAffixColumn : int32 { AffixColId, AffixColPlace, AffixColName, AffixColStrength, AffixColTypes, AffixColWeight, AffixColFirstGain };
	/** Colonnes d'une stat, répétées pour un hybride. */
	enum EAffixGainColumn : int32 { AffixGainColStat, AffixGainColMin1, AffixGainColMax1, AffixGainColMin100, AffixGainColMax100, AffixGainColumnCount };
	enum EAffixChanceColumn : int32 { AffixChanceColSource, AffixChanceColPrefix, AffixChanceColSuffix, AffixChanceColumnCount };

	constexpr int32 AffixMaxRoll = 100;

	TArray<FIkkiAffixGain> ReadAffixGains(const TArray<FString>& Fields)
	{
		TArray<FIkkiAffixGain> Gains;
		for (int32 First = AffixColFirstGain; First + AffixGainColumnCount <= Fields.Num(); First += AffixGainColumnCount)
		{
			if (Fields[First + AffixGainColStat].IsEmpty())
			{
				continue;
			}
			const TOptional<EIkkiBonusStat> Stat = IkkiBonusStats::Find(Fields[First + AffixGainColStat]);
			if (!Stat.IsSet())
			{
				UE_LOG(LogIkkiAffixes, Warning, TEXT("Affixes.csv : « %s », stat « %s » inconnue"), *Fields[AffixColId], *Fields[First + AffixGainColStat]);
				continue;
			}
			FIkkiAffixGain& Gain = Gains.AddDefaulted_GetRef();
			Gain.Stat = Stat.GetValue();
			Gain.Min1 = IkkiCsv::ParseFloat(Fields[First + AffixGainColMin1]);
			Gain.Max1 = IkkiCsv::ParseFloat(Fields[First + AffixGainColMax1]);
			Gain.Min100 = IkkiCsv::ParseFloat(Fields[First + AffixGainColMin100]);
			Gain.Max100 = IkkiCsv::ParseFloat(Fields[First + AffixGainColMax100]);
		}
		return Gains;
	}
}

float FIkkiAffixGain::GetValue(int32 ItemLevel, uint8 Roll) const
{
	const float Low = IkkiBonusStats::ScaleToLevel(Min1, Min100, ItemLevel);
	const float High = IkkiBonusStats::ScaleToLevel(Max1, Max100, ItemLevel);
	return IkkiBonusStats::Round(FMath::Lerp(Low, High, FMath::Min<int32>(Roll, AffixMaxRoll) / static_cast<float>(AffixMaxRoll)));
}

void UIkkiAffixCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadAffixes();
	ReadChances();
	UE_LOG(LogIkkiAffixes, Log, TEXT("%d préfixes et suffixes lus"), Affixes.Num());
}

void UIkkiAffixCatalog::ReadAffixes()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Affixes.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() <= AffixColFirstGain || Fields[AffixColId].IsEmpty())
		{
			continue;
		}
		const TArray<FIkkiAffixGain> Gains = ReadAffixGains(Fields);
		if (Gains.IsEmpty())
		{
			continue;
		}
		FIkkiAffix& Affix = Affixes.AddDefaulted_GetRef();
		Affix.Id = FName(*Fields[AffixColId]);
		Affix.Name = Fields[AffixColName];
		Affix.bPrefix = !Fields[AffixColPlace].Equals(TEXT("SUFFIXE"), ESearchCase::IgnoreCase);
		Affix.Types = UIkkiItemCatalog::ReadTypes(Fields[AffixColTypes]);
		Affix.Gains = Gains;
		Affix.Weight = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[AffixColWeight]));
	}
}

void UIkkiAffixCatalog::ReadChances()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("ChancesAffixes.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() >= AffixChanceColumnCount && !Fields[AffixChanceColSource].IsEmpty())
		{
			FChances& Source = Chances.FindOrAdd(FName(*Fields[AffixChanceColSource]));
			Source.Prefix = IkkiCsv::ParseFloat(Fields[AffixChanceColPrefix]);
			Source.Suffix = IkkiCsv::ParseFloat(Fields[AffixChanceColSuffix]);
		}
	}
}

FName UIkkiAffixCatalog::GetLootSource()
{
	static const FName Source(TEXT("BUTIN"));
	return Source;
}

FName UIkkiAffixCatalog::GetWorkshopSource()
{
	static const FName Source(TEXT("ATELIER"));
	return Source;
}

const FIkkiAffix* UIkkiAffixCatalog::Find(FName Id, bool bPrefix, EIkkiItemType Type) const
{
	return Id.IsNone() ? nullptr : Affixes.FindByPredicate([Id, bPrefix, Type](const FIkkiAffix& Affix)
	{
		return Affix.Id == Id && Affix.bPrefix == bPrefix && Affix.Types.Contains(Type);
	});
}

const FIkkiAffix* UIkkiAffixCatalog::Pick(bool bPrefix, EIkkiItemType Type) const
{
	TArray<const FIkkiAffix*> Candidates;
	float Total = 0.f;
	for (const FIkkiAffix& Affix : Affixes)
	{
		if (Affix.bPrefix == bPrefix && Affix.Weight > 0.f && Affix.Types.Contains(Type))
		{
			Candidates.Add(&Affix);
			Total += Affix.Weight;
		}
	}
	float Draw = FMath::FRandRange(0.f, Total);
	for (const FIkkiAffix* Affix : Candidates)
	{
		Draw -= Affix->Weight;
		if (Draw <= 0.f)
		{
			return Affix;
		}
	}
	return Candidates.IsEmpty() ? nullptr : Candidates.Last();
}

bool UIkkiAffixCatalog::Roll(bool bPrefix, EIkkiItemType Type, FIkkiItemBonuses& Bonuses) const
{
	const FIkkiAffix* Affix = Pick(bPrefix, Type);
	if (!Affix)
	{
		return false;
	}
	(bPrefix ? Bonuses.Prefix : Bonuses.Suffix) = Affix->Id;
	(bPrefix ? Bonuses.PrefixRoll : Bonuses.SuffixRoll) = static_cast<uint8>(FMath::RandRange(0, AffixMaxRoll));
	return true;
}

FIkkiItemInstance UIkkiAffixCatalog::MakeItem(const FIkkiItemDefinition& Item, FName Source) const
{
	FIkkiItemInstance Made(Item.Id);
	const FChances* SourceChances = Chances.Find(Source);
	if (!SourceChances || Item.Type == EIkkiItemType::Material)
	{
		return Made;
	}
	if (FMath::FRandRange(0.f, 100.f) < SourceChances->Prefix)
	{
		Roll(true, Item.Type, Made.Bonuses);
	}
	if (FMath::FRandRange(0.f, 100.f) < SourceChances->Suffix)
	{
		Roll(false, Item.Type, Made.Bonuses);
	}
	return Made;
}
