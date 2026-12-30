#include "Mastery/IkkiMasteryCatalog.h"

#include "Core/IkkiCsv.h"
#include "Data/IkkiItemDefinition.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiMastery, Log, All);

namespace
{
	/** Colonnes de Maitrises.csv, dans cet ordre, et de NiveauxMaitrise.csv. */
	enum EMasteryColumn : int32 { MasteryColId, MasteryColName, MasteryColSource, MasteryColClass, MasteryColSkills, MasteryColXp, MasteryColCombat,
		MasteryColPower, MasteryColPowerPercent, MasteryColDamage, MasteryColDuration, MasteryColCooldown, MasteryColFlux,
		MasteryColIcon, MasteryColLetters, MasteryColColor, MasteryColDescription, MasteryColumnCount };
	enum EMasteryLevelColumn : int32 { MasteryLevelColLevel, MasteryLevelColXp };

	/** Une recharge ou un coût en Flux ne tombe jamais à zéro. */
	constexpr float MasteryMaxReduction = 90.f;

	EIkkiMasterySource ParseMasterySource(const FString& Field)
	{
		static const TMap<FString, EIkkiMasterySource> Sources = {
			{ TEXT("CANON"), EIkkiMasterySource::CannonHit },
			{ TEXT("MISSILE"), EIkkiMasterySource::MissileHit },
			{ TEXT("BOOST"), EIkkiMasterySource::Boost },
			{ TEXT("ESQUIVE"), EIkkiMasterySource::Dodge },
			{ TEXT("UTILISATION"), EIkkiMasterySource::SkillUse },
			{ TEXT("SALVE"), EIkkiMasterySource::BombingHit },
			{ TEXT("ABSORBE"), EIkkiMasterySource::ShieldAbsorb },
			{ TEXT("TOURELLE"), EIkkiMasterySource::TurretHit },
			{ TEXT("SOIN"), EIkkiMasterySource::Heal },
			{ TEXT("MARCHE_ARRIERE"), EIkkiMasterySource::Reverse },
		};
		const EIkkiMasterySource* Source = Sources.Find(Field.ToUpper());
		return Source ? *Source : EIkkiMasterySource::None;
	}
}

void UIkkiMasteryCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadMasteries();
	ReadLevels();
	UE_LOG(LogIkkiMastery, Log, TEXT("%d maîtrises, %d niveaux"), Masteries.Num(), GetMaxLevel());
}

void UIkkiMasteryCatalog::ReadMasteries()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Maitrises.csv")), Rows);
	for (TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() <= MasteryColXp || Fields[MasteryColId].IsEmpty())
		{
			continue;
		}
		Fields.SetNum(MasteryColumnCount); // Colonnes de fin absentes : vides.
		auto GetNumber = [&Fields](int32 Column) { return FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[Column])); };

		FIkkiMasteryDefinition Mastery;
		Mastery.Id = FName(*Fields[MasteryColId].ToUpper());
		Mastery.Name = Fields[MasteryColName];
		Mastery.Source = ParseMasterySource(Fields[MasteryColSource]);
		if (Mastery.Source == EIkkiMasterySource::None)
		{
			UE_LOG(LogIkkiMastery, Warning, TEXT("Maitrises.csv : source inconnue %s pour %s"), *Fields[MasteryColSource], *Mastery.Id.ToString());
			continue;
		}
		Mastery.AircraftClasses = Fields[MasteryColClass].IsEmpty() ? TEXT("*") : Fields[MasteryColClass].ToUpper();
		TArray<FString> SkillIds;
		Fields[MasteryColSkills].ToUpper().ParseIntoArray(SkillIds, TEXT("+"));
		for (const FString& SkillId : SkillIds)
		{
			Mastery.SkillIds.Add(FName(*SkillId.TrimStartAndEnd()));
		}
		Mastery.Xp = GetNumber(MasteryColXp);
		Mastery.bCombatOnly = Fields[MasteryColCombat].ToUpper() == TEXT("OUI");
		Mastery.AtMaximum.Power = GetNumber(MasteryColPower);
		Mastery.AtMaximum.PowerPercent = GetNumber(MasteryColPowerPercent);
		Mastery.AtMaximum.Damage = GetNumber(MasteryColDamage);
		Mastery.AtMaximum.Duration = GetNumber(MasteryColDuration);
		Mastery.AtMaximum.Cooldown = FMath::Min(MasteryMaxReduction, GetNumber(MasteryColCooldown));
		Mastery.AtMaximum.Flux = FMath::Min(MasteryMaxReduction, GetNumber(MasteryColFlux));
		Mastery.Icon = Fields[MasteryColIcon].IsEmpty() ? NAME_None : FName(*Fields[MasteryColIcon]);
		Mastery.Letters = Fields[MasteryColLetters];
		Mastery.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[MasteryColColor]));
		Mastery.Description = Fields[MasteryColDescription];
		Masteries.Add(MoveTemp(Mastery));
	}
}

void UIkkiMasteryCatalog::ReadLevels()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("NiveauxMaitrise.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (!Fields.IsValidIndex(MasteryLevelColXp) || Fields[MasteryLevelColLevel].IsEmpty())
		{
			continue;
		}
		const int32 Level = FCString::Atoi(*Fields[MasteryLevelColLevel]);
		if (Level < 0 || Fields[MasteryLevelColXp].IsEmpty())
		{
			continue; // Le dernier niveau n'a pas d'XP : on n'en sort plus.
		}
		while (XpToNext.Num() <= Level)
		{
			XpToNext.Add(XpToNext.IsEmpty() ? 1.f : XpToNext.Last()); // Ligne oubliée : comme celle d'avant.
		}
		XpToNext[Level] = FMath::Max(1.f, IkkiCsv::ParseFloat(Fields[MasteryLevelColXp]));
	}
}

const FIkkiMasteryDefinition* UIkkiMasteryCatalog::Find(FName Id) const
{
	return Masteries.FindByPredicate([Id](const FIkkiMasteryDefinition& Mastery) { return Mastery.Id == Id; });
}

const FIkkiMasteryDefinition* UIkkiMasteryCatalog::FindForSkill(FName SkillId) const
{
	return Masteries.FindByPredicate([SkillId](const FIkkiMasteryDefinition& Mastery) { return Mastery.SkillIds.Contains(SkillId); });
}

const FIkkiMasteryDefinition* UIkkiMasteryCatalog::FindForSource(EIkkiMasterySource Source) const
{
	return Masteries.FindByPredicate([Source](const FIkkiMasteryDefinition& Mastery) { return Mastery.Source == Source; });
}

const FIkkiMasteryDefinition* UIkkiMasteryCatalog::FindForWeapon(const FIkkiItemDefinition& Weapon) const
{
	const EIkkiMasterySource Source = Weapon.Type == EIkkiItemType::Cannon ? EIkkiMasterySource::CannonHit : EIkkiMasterySource::MissileHit;
	return Masteries.FindByPredicate([Source, &Weapon](const FIkkiMasteryDefinition& Mastery)
	{
		return Mastery.Source == Source && IkkiClassListFits(Mastery.AircraftClasses, Weapon.AircraftClasses);
	});
}

FIkkiMasteryBonus UIkkiMasteryCatalog::GetBonus(const FIkkiMasteryDefinition& Mastery, int32 Level) const
{
	return Mastery.AtMaximum.GetShare(GetMaxLevel() > 0 ? FMath::Clamp(static_cast<float>(Level) / GetMaxLevel(), 0.f, 1.f) : 0.f);
}
