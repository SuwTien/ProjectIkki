#include "Inventory/IkkiAffixCatalog.h"

#include "Core/IkkiCsv.h"
#include "Inventory/IkkiItemCatalog.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiAffixes, Log, All);

namespace
{
	/** Colonnes de Affixes.csv et de ChancesAffixes.csv. */
	enum EAffixColumn : int32 { AffixColId, AffixColPlace, AffixColName, AffixColTypes, AffixColStat, AffixColMin1, AffixColMax1, AffixColMin100, AffixColMax100, AffixColWeight, AffixColumnCount };
	enum EAffixChanceColumn : int32 { AffixChanceColSource, AffixChanceColPrefix, AffixChanceColSuffix, AffixChanceColumnCount };

	constexpr int32 AffixMaxRoll = 100;
}

float FIkkiAffix::GetValue(int32 ItemLevel, uint8 Roll) const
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
		if (Fields.Num() < AffixColumnCount || Fields[AffixColId].IsEmpty())
		{
			continue;
		}
		const TOptional<EIkkiBonusStat> Stat = IkkiBonusStats::Find(Fields[AffixColStat]);
		if (!Stat.IsSet())
		{
			UE_LOG(LogIkkiAffixes, Warning, TEXT("Affixes.csv : « %s » ignoré (stat « %s » inconnue)"), *Fields[AffixColId], *Fields[AffixColStat]);
			continue;
		}
		FIkkiAffix& Affix = Affixes.AddDefaulted_GetRef();
		Affix.Id = FName(*Fields[AffixColId]);
		Affix.Name = Fields[AffixColName];
		Affix.bPrefix = !Fields[AffixColPlace].Equals(TEXT("SUFFIXE"), ESearchCase::IgnoreCase);
		Affix.Types = UIkkiItemCatalog::ReadTypes(Fields[AffixColTypes]);
		Affix.Stat = Stat.GetValue();
		Affix.Min1 = IkkiCsv::ParseFloat(Fields[AffixColMin1]);
		Affix.Max1 = IkkiCsv::ParseFloat(Fields[AffixColMax1]);
		Affix.Min100 = IkkiCsv::ParseFloat(Fields[AffixColMin100]);
		Affix.Max100 = IkkiCsv::ParseFloat(Fields[AffixColMax100]);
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

FIkkiItemInstance UIkkiAffixCatalog::MakeItem(const FIkkiItemDefinition& Item, FName Source) const
{
	FIkkiItemInstance Made(Item.Id);
	const FChances* SourceChances = Chances.Find(Source);
	if (!SourceChances || Item.Type == EIkkiItemType::Material)
	{
		return Made;
	}
	auto Draw = [this, &Item](float Chance, bool bPrefix, FName& OutId, uint8& OutRoll)
	{
		const FIkkiAffix* Affix = FMath::FRandRange(0.f, 100.f) < Chance ? Pick(bPrefix, Item.Type) : nullptr;
		if (Affix)
		{
			OutId = Affix->Id;
			OutRoll = static_cast<uint8>(FMath::RandRange(0, AffixMaxRoll));
		}
	};
	Draw(SourceChances->Prefix, true, Made.Bonuses.Prefix, Made.Bonuses.PrefixRoll);
	Draw(SourceChances->Suffix, false, Made.Bonuses.Suffix, Made.Bonuses.SuffixRoll);
	return Made;
}
