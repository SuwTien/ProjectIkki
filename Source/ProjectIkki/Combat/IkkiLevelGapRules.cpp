#include "Combat/IkkiLevelGapRules.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiLevelGap, Log, All);

namespace
{
	/** Colonnes d'EcartNiveau.csv, dans cet ordre. */
	enum ELevelGapColumn : int32 { GapColGap, GapColDamageCut, GapColEvasion, GapColumnCount };
}

void UIkkiLevelGapRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("EcartNiveau.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < GapColumnCount || Fields[GapColGap].IsEmpty())
		{
			continue;
		}
		FIkkiLevelGapEffect Effect;
		Effect.DamageCut = FMath::Clamp(IkkiCsv::ParseFloat(Fields[GapColDamageCut]), 0.f, 100.f);
		Effect.Evasion = FMath::Clamp(IkkiCsv::ParseFloat(Fields[GapColEvasion]), 0.f, 100.f);
		Lines.Emplace(FCString::Atoi(*Fields[GapColGap]), Effect);
	}
	Lines.Sort([](const TPair<int32, FIkkiLevelGapEffect>& A, const TPair<int32, FIkkiLevelGapEffect>& B) { return A.Key < B.Key; });
	UE_LOG(LogIkkiLevelGap, Log, TEXT("%d lignes d'\u00E9cart de niveau"), Lines.Num());
}

FIkkiLevelGapEffect UIkkiLevelGapRules::GetEffect(int32 LevelGap) const
{
	FIkkiLevelGapEffect Effect;
	for (const TPair<int32, FIkkiLevelGapEffect>& Line : Lines)
	{
		if (Line.Key <= LevelGap)
		{
			Effect = Line.Value;
		}
	}
	return Effect;
}
