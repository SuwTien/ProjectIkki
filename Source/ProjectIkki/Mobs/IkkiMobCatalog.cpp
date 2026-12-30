#include "Mobs/IkkiMobCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiMobs, Log, All);

namespace
{
	/** Colonnes de Mobs.csv, dans cet ordre. */
	enum EMobColumn : int32 { MobColId, MobColName, MobColType, MobColHealth, MobColSpeed, MobColWander, MobColMinHeight, MobColExtraHeight, MobColRespawn, MobColColor, MobColScale, MobColLoot, MobColumnCount,
		/** Colonnes facultatives (une fiche sans elles est pacifique). */
		MobColTemper = MobColumnCount, MobColAttack, MobColumnCountWithAttack, MobColPackHelp = MobColumnCountWithAttack, MobColXp, MobColLevel, MobColHull, MobColDefense, MobColEvasion };

	/** Colonnes d'Attaques.csv, dans cet ordre. */
	enum EAttackColumn : int32 { AttackColId, AttackColType, AttackColDamage, AttackColRange, AttackColInterval, AttackColShotSpeed, AttackColumnCount,
		/** Colonne facultative : virage des tirs à tête chercheuse (degrés/s). */
		AttackColTurnRate = AttackColumnCount };

	EIkkiMobTemper ParseTemper(const FString& Field)
	{
		const FString Upper = Field.ToUpper();
		if (Upper == TEXT("AGRESSIF"))
		{
			return EIkkiMobTemper::Aggressive;
		}
		if (Upper == TEXT("RIPOSTE"))
		{
			return EIkkiMobTemper::Retaliate;
		}
		return Upper == TEXT("FUYARD") ? EIkkiMobTemper::Flee : EIkkiMobTemper::Peaceful;
	}

	EIkkiMobAttackType ParseAttackType(const FString& Field)
	{
		const FString Upper = Field.ToUpper();
		if (Upper == TEXT("MISSILE"))
		{
			return EIkkiMobAttackType::Missile;
		}
		if (Upper == TEXT("KAMIKAZE"))
		{
			return EIkkiMobAttackType::Kamikaze;
		}
		return Upper == TEXT("BOULE") ? EIkkiMobAttackType::Orb : EIkkiMobAttackType::None;
	}

	/** Colonnes de Peuplement.csv, dans cet ordre. */
	enum EPopulationColumn : int32 { PopColZone, PopColMob, PopColCount, PopColumnCount,
		/** Colonnes facultatives : taille des groupes et rayon. */
		PopColMinSize = PopColumnCount, PopColMaxSize, PopColRadius, PopColumnCountWithGroups,
		/** Colonnes facultatives : coin de la map. */
		PopColAreaX = PopColumnCountWithGroups, PopColAreaY, PopColAreaRadius, PopColumnCountWithArea };

	constexpr float MobCsvMetersToCm = 100.f;
	constexpr int32 MobFallbackCount = 200;
}

void UIkkiMobCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadAttacks();
	ReadMobs();
	ReadPopulation();
	UE_LOG(LogIkkiMobs, Log, TEXT("%d fiches de mobs, %d lignes de peuplement"), Mobs.Num(), Population.Num());
}

void UIkkiMobCatalog::ReadAttacks()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Attaques.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < AttackColumnCount || Fields[AttackColId].IsEmpty())
		{
			continue;
		}
		FIkkiMobAttack Attack;
		Attack.Id = FName(*Fields[AttackColId].ToUpper());
		Attack.Type = ParseAttackType(Fields[AttackColType]);
		Attack.Damage = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[AttackColDamage]));
		Attack.Range = FMath::Max(100.f, IkkiCsv::ParseFloat(Fields[AttackColRange]) * MobCsvMetersToCm);
		Attack.FireInterval = FMath::Max(0.2f, IkkiCsv::ParseFloat(Fields[AttackColInterval]));
		Attack.ShotSpeed = FMath::Max(100.f, IkkiCsv::ParseFloat(Fields[AttackColShotSpeed]) * MobCsvMetersToCm);
		if (Fields.Num() > AttackColTurnRate)
		{
			Attack.TurnRate = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[AttackColTurnRate]));
		}
		if (Attack.Type == EIkkiMobAttackType::None)
		{
			UE_LOG(LogIkkiMobs, Warning, TEXT("Attaques.csv : type inconnu %s pour %s"), *Fields[AttackColType], *Attack.Id.ToString());
		}
		Attacks.Add(Attack.Id, Attack);
	}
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
		if (Fields.Num() >= MobColumnCountWithAttack)
		{
			Mob.Temper = ParseTemper(Fields[MobColTemper]);
			if (const FIkkiMobAttack* Attack = Attacks.Find(FName(*Fields[MobColAttack].ToUpper())))
			{
				Mob.Attack = *Attack;
			}
			else if (Mob.Temper == EIkkiMobTemper::Retaliate || Mob.Temper == EIkkiMobTemper::Aggressive)
			{
				UE_LOG(LogIkkiMobs, Warning, TEXT("Mobs.csv : attaque inconnue %s pour %s"), *Fields[MobColAttack], *Mob.Id.ToString());
			}
		}
		Mob.bPackHelp = Fields.IsValidIndex(MobColPackHelp) && Fields[MobColPackHelp].ToUpper() == TEXT("OUI");
		// Expérience : colonne XP, sinon un dixième de sa vie.
		const bool bHasXp = Fields.IsValidIndex(MobColXp) && !Fields[MobColXp].IsEmpty();
		Mob.Xp = FMath::Max(0, FMath::RoundToInt(bHasXp ? IkkiCsv::ParseFloat(Fields[MobColXp]) : Mob.MaxHealth / 10.f));
		Mob.Level = Fields.IsValidIndex(MobColLevel) ? FMath::Max(0, FCString::Atoi(*Fields[MobColLevel])) : 0;
		if (Fields.IsValidIndex(MobColHull) && !Fields[MobColHull].IsEmpty())
		{
			Mob.Hull = FName(*Fields[MobColHull]);
		}
		Mob.Defense = Fields.IsValidIndex(MobColDefense) ? FMath::Clamp(IkkiCsv::ParseFloat(Fields[MobColDefense]), 0.f, 100.f) : 0.f;
		Mob.Evasion = Fields.IsValidIndex(MobColEvasion) ? FMath::Clamp(IkkiCsv::ParseFloat(Fields[MobColEvasion]), 0.f, 100.f) : 0.f;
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
		if (Fields.Num() >= PopColumnCountWithGroups)
		{
			Line.MinSize = FMath::Max(1, FCString::Atoi(*Fields[PopColMinSize]));
			Line.MaxSize = FMath::Max(Line.MinSize, FCString::Atoi(*Fields[PopColMaxSize]));
			Line.Radius = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[PopColRadius]) * MobCsvMetersToCm);
		}
		if (Fields.Num() >= PopColumnCountWithArea)
		{
			Line.AreaCenter = FVector2D(IkkiCsv::ParseFloat(Fields[PopColAreaX]), IkkiCsv::ParseFloat(Fields[PopColAreaY])) * MobCsvMetersToCm;
			Line.AreaRadius = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[PopColAreaRadius]) * MobCsvMetersToCm);
		}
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
			Groups.Add({ Mobs.Find(Line.Mob), Line.Count, Line.MinSize, Line.MaxSize, Line.Radius, Line.AreaCenter, Line.AreaRadius });
		}
	}
	if (Population.Num() == 0)
	{
		Groups.Add({ &DefaultMob, MobFallbackCount });
	}
	return Groups;
}
