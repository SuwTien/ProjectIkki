#include "Inventory/IkkiLootCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiLoot, Log, All);

namespace
{
	/** Colonnes de Butin.csv, dans cet ordre. */
	enum ELootColumn : int32 { LootSource, LootObject, LootChance, LootMin, LootMax, LootColumnCount };

	/** Un groupe peut en appeler un autre, jusqu'à cette profondeur. */
	constexpr int32 LootMaxGroupDepth = 4;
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
		if (Random.FRandRange(0.f, 100.f) < Line.Chance)
		{
			AddLine(Line, Random, Loot, 0);
		}
	}
	return Loot;
}

void UIkkiLootCatalog::AddLine(const FLootLine& Line, FRandomStream& Random, FIkkiLoot& Loot, int32 Depth) const
{
	const int32 Quantity = Random.RandRange(Line.Min, Line.Max);
	if (Line.Object == GetCreditsName())
	{
		Loot.Credits += Quantity;
		return;
	}
	const TArray<FLootLine>* Group = Tables.Find(Line.Object);
	if (!Group)
	{
		for (int32 Copy = 0; Copy < Quantity; ++Copy)
		{
			Loot.Items.Add(Line.Object);
		}
		return;
	}
	// Un groupe : autant de tirages que la quantité. Profondeur limitée (un groupe qui s'appelle lui-même).
	if (Depth >= LootMaxGroupDepth)
	{
		return;
	}
	for (int32 Draw = 0; Draw < Quantity; ++Draw)
	{
		if (const FLootLine* Picked = PickWeighted(*Group, Random))
		{
			AddLine(*Picked, Random, Loot, Depth + 1);
		}
	}
}

const UIkkiLootCatalog::FLootLine* UIkkiLootCatalog::PickWeighted(const TArray<FLootLine>& Lines, FRandomStream& Random) const
{
	float Total = 0.f;
	for (const FLootLine& Line : Lines)
	{
		Total += Line.Chance;
	}
	float Roll = Random.FRandRange(0.f, Total);
	for (const FLootLine& Line : Lines)
	{
		Roll -= Line.Chance;
		if (Roll <= 0.f && Line.Chance > 0.f)
		{
			return &Line;
		}
	}
	return nullptr;
}
