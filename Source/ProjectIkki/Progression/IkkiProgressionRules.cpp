#include "Progression/IkkiProgressionRules.h"

#include "Core/IkkiCsv.h"
#include "Progression/IkkiBonusStats.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiProgression, Log, All);

namespace
{
	/** Colonnes de Niveaux.csv et de Stats.csv. */
	enum ELevelColumn : int32 { LevelColLevel, LevelColXp, LevelColPoints };
	enum EStatColumn : int32 { StatColId, StatColName, StatColPerPoint, StatColUnit, StatColNote, StatColMaximum, StatColSign, StatColIcon, StatColColor, StatColDescription };

	/** Si Niveaux.csv manque : 100 niveaux, 1 point par niveau, même courbe d'XP que le tableau livré. */
	constexpr int32 ProgressionFallbackMaxLevel = 100;
	constexpr int32 ProgressionFallbackPoints = 1;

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
	UE_LOG(LogIkkiProgression, Log, TEXT("Progression : %d niveaux, %d points au maximum"), GetMaxLevel(), GetPointsAtLevel(GetMaxLevel()));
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
	// Une stat absente du tableau garde un nom.
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		Stats[Index].Name = IkkiBonusStats::GetId(static_cast<EIkkiBonusStat>(Index));
	}
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Stats.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (!Fields.IsValidIndex(StatColPerPoint))
		{
			continue;
		}
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			if (Fields[StatColId].ToUpper() == IkkiBonusStats::GetId(static_cast<EIkkiBonusStat>(Index)))
			{
				Stats[Index].Name = Fields[StatColName];
				Stats[Index].ValuePerPoint = IkkiCsv::ParseFloat(Fields[StatColPerPoint]);
				Stats[Index].Unit = Fields.IsValidIndex(StatColUnit) ? Fields[StatColUnit] : FString();
				Stats[Index].Note = Fields.IsValidIndex(StatColNote) ? Fields[StatColNote] : FString();
				Stats[Index].Maximum = Fields.IsValidIndex(StatColMaximum) ? FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[StatColMaximum])) : 0.f;
				Stats[Index].ShownSign = Fields.IsValidIndex(StatColSign) && Fields[StatColSign].TrimStartAndEnd().ToUpper() == TEXT("MOINS") ? -1.f : 1.f;
				if (Fields.IsValidIndex(StatColDescription))
				{
					Stats[Index].Icon = FName(*Fields[StatColIcon]);
					Stats[Index].Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[StatColColor]));
					Stats[Index].Description = Fields[StatColDescription];
				}
			}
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
