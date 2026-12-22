#include "Progression/IkkiProgressionRules.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiProgression, Log, All);

namespace
{
	/** Colonnes de Niveaux.csv et de Stats.csv. */
	enum ELevelColumn : int32 { LevelColLevel, LevelColXp, LevelColPoints };
	enum EStatColumn : int32 { StatColId, StatColName, StatColClass, StatColAtZero, StatColAtMax, StatColUnit };

	/** Identifiants des stats dans Stats.csv, dans l'ordre de EIkkiStat. */
	const TCHAR* const StatCsvIds[IkkiStatCount] = { TEXT("ATTAQUE"), TEXT("DEFENSE"), TEXT("EVASION"), TEXT("VIE"), TEXT("FLUX") };

	/** Si Niveaux.csv manque : 100 niveaux, 5 points par niveau, même courbe d'XP que le tableau livré. */
	constexpr int32 ProgressionFallbackMaxLevel = 100;
	constexpr int32 ProgressionFallbackPoints = 5;

	constexpr TCHAR AllClassesKey = TEXT('*');

	/** Colonnes de Reprise.csv ; prix si le tableau manque. */
	enum ERefundColumn : int32 { RefundColFirst, RefundColLast, RefundColItem, RefundColQuantity };
	constexpr int32 RefundFallbackCredits = 100;
}

void UIkkiProgressionRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadLevels();
	ReadStats();
	ReadRefunds();
	UE_LOG(LogIkkiProgression, Log, TEXT("Progression : %d niveaux, %d points au maximum"), GetMaxLevel(), GetMaxPoints());
}

void UIkkiProgressionRules::ReadLevels()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Niveaux.csv")), Rows);
	TMap<int32, FLevelRow> ByLevel;
	int32 Highest = 0;
	for (const TArray<FString>& Fields : Rows)
	{
		const int32 Level = Fields.IsValidIndex(LevelColLevel) ? FCString::Atoi(*Fields[LevelColLevel]) : 0;
		if (Level <= 0)
		{
			continue;
		}
		FLevelRow Row;
		Row.XpToNext = Fields.IsValidIndex(LevelColXp) ? FMath::Max(0, FMath::RoundToInt(IkkiCsv::ParseFloat(Fields[LevelColXp]))) : 0;
		Row.Points = Fields.IsValidIndex(LevelColPoints) ? FMath::Max(0, FCString::Atoi(*Fields[LevelColPoints])) : ProgressionFallbackPoints;
		ByLevel.Add(Level, Row);
		Highest = FMath::Max(Highest, Level);
	}
	const int32 Count = Highest > 0 ? Highest : ProgressionFallbackMaxLevel;
	Levels.SetNum(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (const FLevelRow* Row = ByLevel.Find(Index + 1))
		{
			Levels[Index] = *Row;
		}
		else
		{
			Levels[Index].XpToNext = FMath::RoundToInt(50.f + 10.f * FMath::Pow(float(Index), 1.5f));
			Levels[Index].Points = ProgressionFallbackPoints;
		}
		// Une ligne sans XP bloquerait la montée : 1 au minimum, sauf au dernier niveau.
		Levels[Index].XpToNext = Index + 1 < Count ? FMath::Max(1, Levels[Index].XpToNext) : 0;
	}
}

void UIkkiProgressionRules::ReadStats()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Stats.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (!Fields.IsValidIndex(StatColAtMax))
		{
			continue;
		}
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			if (Fields[StatColId].ToUpper() != StatCsvIds[Index])
			{
				continue;
			}
			FIkkiStatDefinition Stat;
			Stat.Name = Fields[StatColName];
			Stat.ValueAtZero = IkkiCsv::ParseFloat(Fields[StatColAtZero]);
			Stat.ValueAtMax = IkkiCsv::ParseFloat(Fields[StatColAtMax]);
			Stat.Unit = Fields.IsValidIndex(StatColUnit) ? Fields[StatColUnit] : FString();
			// Une ligne peut viser plusieurs classes (« TS ») ou toutes (« * »).
			const FString Classes = Fields[StatColClass].IsEmpty() ? FString(TEXT("*")) : Fields[StatColClass].ToUpper();
			for (const TCHAR Class : Classes)
			{
				StatsByClass.FindOrAdd(Class).Stats[Index] = Stat;
			}
		}
	}
	// Ligne « * » de secours, pour qu'une stat ait toujours un nom.
	FClassStats& Fallback = StatsByClass.FindOrAdd(AllClassesKey);
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		if (Fallback.Stats[Index].Name.IsEmpty())
		{
			Fallback.Stats[Index].Name = StatCsvIds[Index];
		}
	}
}

int32 UIkkiProgressionRules::GetXpToNext(int32 Level) const
{
	return Levels.IsValidIndex(Level - 1) ? Levels[Level - 1].XpToNext : 0;
}

int32 UIkkiProgressionRules::GetPointsAtLevel(int32 Level) const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < Level && Index < Levels.Num(); ++Index)
	{
		Total += Levels[Index].Points;
	}
	return Total;
}

const FIkkiStatDefinition& UIkkiProgressionRules::GetStat(TCHAR Class, EIkkiStat Stat) const
{
	const int32 Index = static_cast<int32>(Stat);
	const FClassStats* ForClass = StatsByClass.Find(Class);
	if (ForClass && !ForClass->Stats[Index].Name.IsEmpty())
	{
		return ForClass->Stats[Index];
	}
	return StatsByClass.FindChecked(AllClassesKey).Stats[Index];
}

float UIkkiProgressionRules::GetStatValue(TCHAR Class, EIkkiStat Stat, int32 Points) const
{
	const FIkkiStatDefinition& Definition = GetStat(Class, Stat);
	const float Alpha = FMath::Clamp(float(Points) / FMath::Max(1, GetMaxPoints()), 0.f, 1.f);
	return FMath::Lerp(Definition.ValueAtZero, Definition.ValueAtMax, Alpha);
}

void UIkkiProgressionRules::ReadRefunds()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Reprise.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		const int32 First = Fields.IsValidIndex(RefundColQuantity) ? FCString::Atoi(*Fields[RefundColFirst]) : 0;
		if (First <= 0)
		{
			continue;
		}
		FRefundTier Tier;
		Tier.First = First;
		Tier.Last = Fields[RefundColLast].IsEmpty() ? MAX_int32 : FCString::Atoi(*Fields[RefundColLast]);
		const FString Item = Fields[RefundColItem].ToUpper();
		Tier.Cost.ItemId = Item.IsEmpty() || Item == TEXT("CREDITS") ? NAME_None : FName(*Item);
		Tier.Cost.Quantity = FMath::Max(0, FCString::Atoi(*Fields[RefundColQuantity]));
		RefundTiers.Add(Tier);
	}
}

FIkkiRefundCost UIkkiProgressionRules::GetRefundCost(int32 RefundedSoFar) const
{
	const int32 Next = RefundedSoFar + 1;
	for (const FRefundTier& Tier : RefundTiers)
	{
		if (Next >= Tier.First && Next <= Tier.Last)
		{
			return Tier.Cost;
		}
	}
	// Au-delà du tableau : le prix du dernier palier ; sans tableau, des crédits.
	if (RefundTiers.Num() > 0)
	{
		return RefundTiers.Last().Cost;
	}
	FIkkiRefundCost Fallback;
	Fallback.Quantity = RefundFallbackCredits;
	return Fallback;
}
