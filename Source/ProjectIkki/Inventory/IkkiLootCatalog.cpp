#include "Inventory/IkkiLootCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiLoot, Log, All);

namespace
{
	/** Colonnes de Butin.csv, dans cet ordre. */
	enum ELootColumn : int32 { LootSource, LootObject, LootChance, LootMin, LootMax, LootColumnCount };
}

FName UIkkiLootCatalog::GetCreditsName()
{
	static const FName CreditsName(TEXT("CREDITS"));
	return CreditsName;
}

void UIkkiLootCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Butin.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < LootColumnCount || Fields[LootSource].IsEmpty() || Fields[LootObject].IsEmpty())
		{
			continue;
		}
		FLootLine Line;
		Line.Object = FName(*Fields[LootObject].ToUpper());
		Line.Chance = FMath::Clamp(IkkiCsv::ParseFloat(Fields[LootChance]), 0.f, 100.f);
		Line.Min = FMath::Max(0, FCString::Atoi(*Fields[LootMin]));
		Line.Max = FMath::Max(Line.Min, FCString::Atoi(*Fields[LootMax]));
		Tables.FindOrAdd(FName(*Fields[LootSource].ToUpper())).Add(Line);
	}
	UE_LOG(LogIkkiLoot, Log, TEXT("%d tables de butin lues"), Tables.Num());
}

FIkkiLoot UIkkiLootCatalog::Roll(FName Source, FRandomStream& Random) const
{
	FIkkiLoot Loot;
	const TArray<FLootLine>* Lines = Tables.Find(Source);
	if (!Lines)
	{
		return Loot;
	}
	for (const FLootLine& Line : *Lines)
	{
		if (Random.FRandRange(0.f, 100.f) >= Line.Chance)
		{
			continue;
		}
		const int32 Quantity = Random.RandRange(Line.Min, Line.Max);
		if (Line.Object == GetCreditsName())
		{
			Loot.Credits += Quantity;
		}
		else
		{
			for (int32 Copy = 0; Copy < Quantity; ++Copy)
			{
				Loot.Items.Add(Line.Object);
			}
		}
	}
	return Loot;
}
