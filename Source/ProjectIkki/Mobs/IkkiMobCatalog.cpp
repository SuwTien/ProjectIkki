#include "Mobs/IkkiMobCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiMobs, Log, All);

namespace
{
	/** Colonnes de Mobs.csv, dans cet ordre. */
	enum EMobColumn : int32 { MobColId, MobColName, MobColType, MobColHealth, MobColSpeed, MobColWander, MobColMinHeight, MobColExtraHeight, MobColRespawn, MobColColor, MobColScale, MobColLoot, MobColumnCount };

	/** Colonnes de Peuplement.csv, dans cet ordre. */
	enum EPopulationColumn : int32 { PopColZone, PopColMob, PopColCount, PopColumnCount };

	constexpr float MobCsvMetersToCm = 100.f;
	constexpr int32 MobFallbackCount = 200;
}

void UIkkiMobCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadMobs();
	ReadPopulation();
	UE_LOG(LogIkkiMobs, Log, TEXT("%d fiches de mobs, %d lignes de peuplement"), Mobs.Num(), Population.Num());
}

void UIkkiMobCatalog::ReadMobs()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Mobs.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < MobColumnCount || Fields[MobColId].IsEmpty())
		{
			continue;
		}
		FIkkiMobSettings Mob;
		Mob.Id = FName(*Fields[MobColId].ToUpper());
		Mob.Name = Fields[MobColName];
		Mob.Movement = Fields[MobColType].ToUpper() == TEXT("SOL") ? EIkkiMobMovement::Ground : EIkkiMobMovement::Flying;
		Mob.MaxHealth = FMath::Max(1.f, IkkiCsv::ParseFloat(Fields[MobColHealth]));
		Mob.Speed = FMath::Max(1.f, IkkiCsv::ParseFloat(Fields[MobColSpeed]) * MobCsvMetersToCm);
		Mob.WanderDistance = FMath::Max(100.f, IkkiCsv::ParseFloat(Fields[MobColWander]) * MobCsvMetersToCm);
		Mob.MinClearance = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[MobColMinHeight]) * MobCsvMetersToCm);
		Mob.ExtraHeight = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[MobColExtraHeight]) * MobCsvMetersToCm);
		Mob.RespawnDelay = FMath::Max(1.f, IkkiCsv::ParseFloat(Fields[MobColRespawn]));
		Mob.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[MobColColor]));
		Mob.Scale = FMath::Clamp(IkkiCsv::ParseFloat(Fields[MobColScale]), 0.2f, 10.f);
		Mob.LootSource = FName(*Fields[MobColLoot].ToUpper());
		Mobs.Add(Mob.Id, Mob);
	}
}

void UIkkiMobCatalog::ReadPopulation()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Peuplement.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < PopColumnCount || Fields[PopColMob].IsEmpty())
		{
			continue;
		}
		FPopulationLine Line;
		Line.ZoneIndex = FCString::Atoi(*Fields[PopColZone]) - 1;
		Line.Mob = FName(*Fields[PopColMob].ToUpper());
		Line.Count = FMath::Max(0, FCString::Atoi(*Fields[PopColCount]));
		if (!Mobs.Contains(Line.Mob))
		{
			UE_LOG(LogIkkiMobs, Warning, TEXT("Peuplement.csv : mob inconnu %s"), *Line.Mob.ToString());
			continue;
		}
		Population.Add(Line);
	}
}

TArray<FIkkiMobGroup> UIkkiMobCatalog::GetPopulation(int32 ZoneIndex) const
{
	TArray<FIkkiMobGroup> Groups;
	for (const FPopulationLine& Line : Population)
	{
		if (Line.ZoneIndex == ZoneIndex && Line.Count > 0)
		{
			Groups.Add({ Mobs.Find(Line.Mob), Line.Count });
		}
	}
	if (Population.Num() == 0)
	{
		Groups.Add({ &DefaultMob, MobFallbackCount });
	}
	return Groups;
}
