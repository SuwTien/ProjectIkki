#include "Skills/IkkiSkillCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiSkills, Log, All);

namespace
{
	/** Colonnes de Competences.csv, dans cet ordre. */
	enum ESkillColumn : int32 { SkillColId, SkillColLevel, SkillColName, SkillColClass, SkillColEffect, SkillColPower, SkillColDuration, SkillColCooldown, SkillColColor, SkillColDescription, SkillColFlux, SkillColGroup, SkillColPrice, SkillColFree, SkillColIcon, SkillColLetters, SkillColTarget, SkillColCount, SkillColPrecision, SkillColSoon, SkillColPierce, SkillColumnCount };

	EIkkiSkillEffect ParseSkillEffect(const FString& Field)
	{
		static const TMap<FString, EIkkiSkillEffect> Effects = {
			{ TEXT("REPARATION"), EIkkiSkillEffect::Repair },
			{ TEXT("ATTAQUE"), EIkkiSkillEffect::AttackBuff },
			{ TEXT("DEFENSE"), EIkkiSkillEffect::DefenseBuff },
			{ TEXT("EVASION"), EIkkiSkillEffect::EvasionBuff },
			{ TEXT("BOUCLIER"), EIkkiSkillEffect::Shield },
			{ TEXT("MISSILES"), EIkkiSkillEffect::MultiMissile },
			{ TEXT("GROUPE"), EIkkiSkillEffect::Group },
			{ TEXT("TONNEAUX"), EIkkiSkillEffect::FreeRolls },
			{ TEXT("CADENCE"), EIkkiSkillEffect::FireRateBuff },
			{ TEXT("VOLTE_FACE"), EIkkiSkillEffect::HalfTurn },
			{ TEXT("SAUT_ARRIERE"), EIkkiSkillEffect::BackJump },
			{ TEXT("BOMBES_SOL"), EIkkiSkillEffect::GroundBombs },
			{ TEXT("BOMBES_AIR"), EIkkiSkillEffect::AirBombs },
			{ TEXT("MINES"), EIkkiSkillEffect::Mines },
			{ TEXT("TOURELLE"), EIkkiSkillEffect::Turret },
			{ TEXT("DOME"), EIkkiSkillEffect::Dome },
			{ TEXT("PROVOCATION"), EIkkiSkillEffect::Taunt },
			{ TEXT("BOUCLIER_RENDU"), EIkkiSkillEffect::ShieldRepair },
			{ TEXT("FLUX_RENDU"), EIkkiSkillEffect::FluxGift },
			{ TEXT("MARCHE_ARRIERE"), EIkkiSkillEffect::Reverse },
		};
		const EIkkiSkillEffect* Effect = Effects.Find(Field.ToUpper());
		return Effect ? *Effect : EIkkiSkillEffect::None;
	}

	EIkkiSkillTarget ParseSkillTarget(const FString& Field)
	{
		const FString Upper = Field.TrimStartAndEnd().ToUpper();
		if (Upper == TEXT("MEMBRE"))
		{
			return EIkkiSkillTarget::Member;
		}
		if (Upper == TEXT("FORMATION"))
		{
			return EIkkiSkillTarget::Formation;
		}
		return Upper == TEXT("JOUEUR") ? EIkkiSkillTarget::Player : EIkkiSkillTarget::Self;
	}
}

void UIkkiSkillCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Competences.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < SkillColDescription || Fields[SkillColId].IsEmpty())
		{
			continue;
		}
		FIkkiSkillDefinition Skill;
		Skill.Id = FName(*Fields[SkillColId].ToUpper());
		Skill.Level = FMath::Max(1, FCString::Atoi(*Fields[SkillColLevel]));
		Skill.Name = Fields[SkillColName];
		Skill.AircraftClasses = Fields[SkillColClass].IsEmpty() ? TEXT("*") : Fields[SkillColClass].ToUpper();
		Skill.Effect = ParseSkillEffect(Fields[SkillColEffect]);
		Skill.Power = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SkillColPower]));
		Skill.Duration = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SkillColDuration]));
		Skill.Cooldown = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SkillColCooldown])); // 0 : pas de recharge, seul le Flux limite.
		Skill.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[SkillColColor]));
		Skill.Description = Fields.IsValidIndex(SkillColDescription) ? Fields[SkillColDescription] : FString();
		Skill.FluxCost = Fields.IsValidIndex(SkillColFlux) ? FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SkillColFlux])) : 0.f;
		Skill.Price = Fields.IsValidIndex(SkillColPrice) ? FMath::Max(0, FCString::Atoi(*Fields[SkillColPrice])) : 0;
		Skill.bFree = Fields.IsValidIndex(SkillColFree) && Fields[SkillColFree].ToUpper() == TEXT("OUI");
		Skill.Icon = Fields.IsValidIndex(SkillColIcon) && !Fields[SkillColIcon].IsEmpty() ? FName(*Fields[SkillColIcon]) : NAME_None;
		Skill.Letters = Fields.IsValidIndex(SkillColLetters) ? Fields[SkillColLetters].TrimStartAndEnd() : FString();
		Skill.Target = Fields.IsValidIndex(SkillColTarget) ? ParseSkillTarget(Fields[SkillColTarget]) : EIkkiSkillTarget::Self;
		Skill.Count = Fields.IsValidIndex(SkillColCount) ? FMath::Max(0, FCString::Atoi(*Fields[SkillColCount])) : 0;
		Skill.Precision = Fields.IsValidIndex(SkillColPrecision) ? FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SkillColPrecision])) : 0.f;
		Skill.Pierce = Fields.IsValidIndex(SkillColPierce) ? FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SkillColPierce])) : 0.f;
		Skill.bSoon = Fields.IsValidIndex(SkillColSoon) && Fields[SkillColSoon].ToUpper() == TEXT("OUI");
		if (Fields.IsValidIndex(SkillColGroup))
		{
			TArray<FString> Parts;
			Fields[SkillColGroup].ToUpper().ParseIntoArray(Parts, TEXT("+"));
			for (const FString& Part : Parts)
			{
				Skill.GroupParts.Add(FName(*Part.TrimStartAndEnd()));
			}
		}
		if (Skill.Effect == EIkkiSkillEffect::None)
		{
			UE_LOG(LogIkkiSkills, Warning, TEXT("Competences.csv : effet inconnu %s pour %s"), *Fields[SkillColEffect], *Skill.Id.ToString());
			continue;
		}
		IndexById.FindOrAdd(Skill.Id).Add(Skills.Add(Skill));
	}
	for (TPair<FName, TArray<int32>>& Levels : IndexById)
	{
		Levels.Value.Sort([this](int32 A, int32 B) { return Skills[A].Level < Skills[B].Level; });
		// Rangs 1, 2, 3… : changer le niveau requis dans le tableau ne change pas les achats.
		for (int32 Position = 0; Position < Levels.Value.Num(); ++Position)
		{
			Skills[Levels.Value[Position]].Rank = Position + 1;
		}
	}
	UE_LOG(LogIkkiSkills, Log, TEXT("%d compétences"), Skills.Num());
}

const FIkkiSkillDefinition* UIkkiSkillCatalog::Find(FName Id, int32 Level) const
{
	const TArray<int32>* Levels = IndexById.Find(Id);
	if (!Levels || Levels->IsEmpty())
	{
		return nullptr;
	}
	// Le plus haut niveau atteint ; au moins le premier.
	const FIkkiSkillDefinition* Best = &Skills[(*Levels)[0]];
	for (const int32 Index : *Levels)
	{
		if (Skills[Index].Level <= Level)
		{
			Best = &Skills[Index];
		}
	}
	return Best;
}

const FIkkiSkillDefinition* UIkkiSkillCatalog::FindRank(FName Id, int32 Rank) const
{
	const TArray<int32>* Ranks = IndexById.Find(Id);
	if (!Ranks || Ranks->IsEmpty() || Rank <= 0)
	{
		return nullptr;
	}
	// Un rang retiré du tableau : le plus haut qui reste.
	return &Skills[(*Ranks)[FMath::Min(Rank, Ranks->Num()) - 1]];
}

const FIkkiSkillDefinition* UIkkiSkillCatalog::FindNextRank(FName Id, int32 OwnedRank) const
{
	const TArray<int32>* Ranks = IndexById.Find(Id);
	return Ranks && Ranks->IsValidIndex(OwnedRank) ? &Skills[(*Ranks)[OwnedRank]] : nullptr;
}

void UIkkiSkillCatalog::GetRanks(FName Id, TArray<const FIkkiSkillDefinition*>& OutRanks) const
{
	if (const TArray<int32>* Levels = IndexById.Find(Id))
	{
		for (const int32 Index : *Levels)
		{
			OutRanks.Add(&Skills[Index]);
		}
	}
}

void UIkkiSkillCatalog::GetForClass(const FString& Classes, TArray<const FIkkiSkillDefinition*>& OutSkills) const
{
	for (const FIkkiSkillDefinition& Skill : Skills)
	{
		if (Skill.FitsClass(Classes) && Find(Skill.Id) == &Skill)
		{
			OutSkills.Add(&Skill);
		}
	}
}

FString UIkkiSkillCatalog::GetEffectText(const FIkkiSkillDefinition& Skill)
{
	const int32 Power = FMath::RoundToInt(Skill.Power);
	const int32 Duration = FMath::RoundToInt(Skill.Duration);
	switch (Skill.Effect)
	{
	case EIkkiSkillEffect::Repair: return FString::Printf(TEXT("Rend %d points de vie"), Power);
	case EIkkiSkillEffect::ShieldRepair: return FString::Printf(TEXT("Rend %d points de bouclier"), Power);
	case EIkkiSkillEffect::AttackBuff:
	{
		FString Text = FString::Printf(TEXT("+%d %% de d\u00E9g\u00E2ts"), Power);
		if (Skill.Precision > 0.f)
		{
			Text += FString::Printf(TEXT(", +%d %% de pr\u00E9cision"), FMath::RoundToInt(Skill.Precision));
		}
		if (Skill.Pierce > 0.f)
		{
			Text += FString::Printf(TEXT(", %d %% de p\u00E9n\u00E9tration"), FMath::RoundToInt(Skill.Pierce));
		}
		return Text + FString::Printf(TEXT(" pendant %d s"), Duration);
	}
	case EIkkiSkillEffect::DefenseBuff: return FString::Printf(TEXT("-%d %% de d\u00E9g\u00E2ts re\u00E7us pendant %d s"), Power, Duration);
	case EIkkiSkillEffect::EvasionBuff: return FString::Printf(TEXT("%d %% de chances d'esquiver un tir pendant %d s"), Power, Duration);
	case EIkkiSkillEffect::Shield: return FString::Printf(TEXT("Bouclier de %d points pendant %d s"), Power, Duration);
	case EIkkiSkillEffect::MultiMissile: return FString::Printf(TEXT("%d salves de missiles par tir pendant %d s"), Power, Duration);
	case EIkkiSkillEffect::GroundBombs: return FString::Printf(TEXT("Missiles vers le sol, sans viser : +%d munitions par tir, +%d %% de d\u00E9g\u00E2ts"), Skill.Count, Power);
	case EIkkiSkillEffect::AirBombs: return FString::Printf(TEXT("Missiles droit devant, sans viser : +%d munitions par tir, +%d %% de d\u00E9g\u00E2ts"), Skill.Count, Power);
	case EIkkiSkillEffect::Turret: return FString::Printf(TEXT("Immobile, canon \u00E0 360\u00B0 qui suit la cible, +%d %% de d\u00E9g\u00E2ts au canon"), Power);
	case EIkkiSkillEffect::Reverse: return TEXT("S fait reculer \u00E0 la vitesse normale du moteur");
	case EIkkiSkillEffect::HalfTurn: return TEXT("Demi-tour sur place");
	case EIkkiSkillEffect::BackJump: return FString::Printf(TEXT("Recule de %d m en %d s, puis repart"), Power, Duration);
	case EIkkiSkillEffect::Dome: return FString::Printf(TEXT("Immobile pendant %d s : -%d %% de d\u00E9g\u00E2ts re\u00E7us pour toi et ta formation \u00E0 moins de %d m"), Duration, Power, Skill.Count);
	case EIkkiSkillEffect::Taunt: return FString::Printf(TEXT("Les mobs \u00E0 moins de %d m t'attaquent toi pendant %d s"), Power, Duration);
	case EIkkiSkillEffect::FreeRolls: return TEXT("Tonneaux sans recharge");
	case EIkkiSkillEffect::FireRateBuff: return FString::Printf(TEXT("-%d %% de temps entre deux balles du canon pendant %d s"), Power, Duration);
	case EIkkiSkillEffect::Mines: return FString::Printf(TEXT("L\u00E2che %d mines derri\u00E8re, %d d\u00E9g\u00E2ts chacune"), Skill.Count, Power);
	case EIkkiSkillEffect::FluxGift: return FString::Printf(TEXT("Rend %d de Flux"), Power);
	case EIkkiSkillEffect::Group:
	{
		TArray<FString> Parts;
		for (const FName& Part : Skill.GroupParts)
		{
			Parts.Add(Part.ToString());
		}
		return FString::Printf(TEXT("Lance ensemble : %s"), *FString::Join(Parts, TEXT(" + ")));
	}
	default: return FString();
	}
}
