#include "Progression/IkkiProgressionRules.h"

#include "Core/IkkiCsv.h"
#include "Data/IkkiItemDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiProgression, Log, All);

namespace
{
	/** Colonnes de Stats.csv. */
	enum EStatColumn : int32 { StatColId, StatColName, StatColAtZero, StatColAtMax, StatColUnit, StatColumnCount };

	/** Identifiants des stats dans Stats.csv, dans l'ordre de EIkkiStat. */
	const TCHAR* const StatCsvIds[IkkiStatCount] = { TEXT("ATTAQUE"), TEXT("DEFENSE"), TEXT("EVASION"), TEXT("VIE") };

	/** Si Niveaux.csv manque : 100 niveaux, même courbe que le tableau livré. */
	constexpr int32 ProgressionFallbackMaxLevel = 100;
}

void UIkkiProgressionRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadLevels();
	ReadStats();
	UE_LOG(LogIkkiProgression, Log, TEXT("Progression : %d niveaux, %d points au maximum"), GetMaxLevel(), GetMaxPoints());
}

void UIkkiProgressionRules::ReadLevels()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Niveaux.csv")), Rows);
	TMap<int32, int32> ByLevel;
	int32 Highest = 0;
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() >= 2 && !Fields[0].IsEmpty())
		{
			const int32 Level = FCString::Atoi(*Fields[0]);
			ByLevel.Add(Level, FMath::Max(1, FMath::RoundToInt(IkkiCsv::ParseFloat(Fields[1]))));
			Highest = FMath::Max(Highest, Level);
		}
	}
	// Une ligne par niveau, sauf le dernier (on ne le dépasse pas).
	const int32 Count = Highest > 0 ? Highest : ProgressionFallbackMaxLevel - 1;
	XpToNext.SetNum(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32* Xp = ByLevel.Find(Index + 1);
		XpToNext[Index] = Xp ? *Xp : FMath::RoundToInt(50.f + 10.f * FMath::Pow(float(Index), 1.5f));
	}
}

void UIkkiProgressionRules::ReadStats()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Stats.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < StatColUnit)
		{
			continue;
		}
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			if (Fields[StatColId].ToUpper() == StatCsvIds[Index])
			{
				FIkkiStatDefinition& Stat = Stats[Index];
				Stat.Name = Fields[StatColName];
				Stat.ValueAtZero = IkkiCsv::ParseFloat(Fields[StatColAtZero]);
				Stat.ValueAtMax = IkkiCsv::ParseFloat(Fields[StatColAtMax]);
				Stat.Unit = Fields.IsValidIndex(StatColUnit) ? Fields[StatColUnit] : FString();
			}
		}
	}
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		if (Stats[Index].Name.IsEmpty())
		{
			Stats[Index].Name = StatCsvIds[Index];
			UE_LOG(LogIkkiProgression, Warning, TEXT("Stats.csv : pas de ligne %s"), StatCsvIds[Index]);
		}
	}
}

int32 UIkkiProgressionRules::GetXpToNext(int32 Level) const
{
	return XpToNext.IsValidIndex(Level - 1) ? XpToNext[Level - 1] : 0;
}

int32 UIkkiProgressionRules::GetMaxPoints() const
{
	// Points de classe (une classe) + points de joueur (toutes les classes).
	return GetMaxLevel() * (1 + UE_ARRAY_COUNT(IkkiAircraftClass::All));
}

float UIkkiProgressionRules::GetStatValue(EIkkiStat Stat, int32 Points) const
{
	const FIkkiStatDefinition& Definition = GetStat(Stat);
	const float Alpha = FMath::Clamp(float(Points) / FMath::Max(1, GetMaxPoints()), 0.f, 1.f);
	return FMath::Lerp(Definition.ValueAtZero, Definition.ValueAtMax, Alpha);
}
