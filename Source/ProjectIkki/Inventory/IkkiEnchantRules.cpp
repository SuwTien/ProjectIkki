#include "Inventory/IkkiEnchantRules.h"

#include "Core/IkkiCsv.h"
#include "Inventory/IkkiItemCatalog.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiEnchants, Log, All);

namespace
{
	/** Colonnes de Enchantements.csv et de NiveauxEnchantement.csv. */
	enum EEnchantColumn : int32 { EnchantColType, EnchantColStat, EnchantColGain1, EnchantColGain100, EnchantColumnCount };
	enum EEnchantLevelColumn : int32 { EnchantLevelColLevel, EnchantLevelColChance, EnchantLevelColLoss, EnchantLevelColCredits, EnchantLevelColFirstIngredient };
}

void UIkkiEnchantRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Enchantements.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < EnchantColumnCount || Fields[EnchantColType].IsEmpty())
		{
			continue;
		}
		const TOptional<EIkkiBonusStat> Stat = IkkiBonusStats::Find(Fields[EnchantColStat]);
		if (!Stat.IsSet())
		{
			UE_LOG(LogIkkiEnchants, Warning, TEXT("Enchantements.csv : stat « %s » inconnue"), *Fields[EnchantColStat]);
			continue;
		}
		FIkkiEnchantChoice Choice;
		Choice.Stat = Stat.GetValue();
		Choice.Gain1 = IkkiCsv::ParseFloat(Fields[EnchantColGain1]);
		Choice.Gain100 = IkkiCsv::ParseFloat(Fields[EnchantColGain100]);
		for (const EIkkiItemType Type : UIkkiItemCatalog::ReadTypes(Fields[EnchantColType]))
		{
			Choices[static_cast<int32>(Type)].Add(Choice);
		}
	}

	TArray<TArray<FString>> LevelRows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("NiveauxEnchantement.csv")), LevelRows);
	for (const TArray<FString>& Fields : LevelRows)
	{
		if (Fields.Num() <= EnchantLevelColCredits || Fields[EnchantLevelColLevel].IsEmpty())
		{
			continue;
		}
		FIkkiEnchantLevel& Level = Levels.AddDefaulted_GetRef();
		Level.Chance = FMath::Clamp(IkkiCsv::ParseFloat(Fields[EnchantLevelColChance]), 0.f, 100.f);
		Level.LevelsLost = FMath::Max(0, FCString::Atoi(*Fields[EnchantLevelColLoss]));
		Level.Cost.Credits = FMath::Max(0, FCString::Atoi(*Fields[EnchantLevelColCredits]));
		Level.Cost.ReadIngredients(Fields, EnchantLevelColFirstIngredient);
	}
	UE_LOG(LogIkkiEnchants, Log, TEXT("%d niveaux d'enchantement lus"), Levels.Num());
}

const FIkkiEnchantChoice* UIkkiEnchantRules::FindChoice(EIkkiItemType Type, EIkkiBonusStat Stat) const
{
	return GetChoices(Type).FindByPredicate([Stat](const FIkkiEnchantChoice& Choice) { return Choice.Stat == Stat; });
}
