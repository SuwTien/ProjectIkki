#include "UI/Skills/IkkiSkillComparison.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/GameInstance.h"
#include "Skills/IkkiSkillCatalog.h"

namespace
{
	const TCHAR* const SkillPercent = TEXT("%");

	/** Nom et unité de la colonne Puissance selon l'effet ; nom vide = elle ne sert pas. */
	void DescribeSkillPower(EIkkiSkillEffect Effect, FString& OutName, FString& OutUnit)
	{
		switch (Effect)
		{
		case EIkkiSkillEffect::Repair: OutName = TEXT("Vie rendue"); break;
		case EIkkiSkillEffect::ShieldRepair: OutName = TEXT("Bouclier rendu"); break;
		case EIkkiSkillEffect::FluxGift: OutName = TEXT("Flux rendu"); break;
		case EIkkiSkillEffect::Shield: OutName = TEXT("D\u00E9g\u00E2ts absorb\u00E9s"); break;
		case EIkkiSkillEffect::AttackBuff: OutName = TEXT("Attaque"); OutUnit = SkillPercent; break;
		case EIkkiSkillEffect::DefenseBuff:
		case EIkkiSkillEffect::Dome: OutName = TEXT("D\u00E9fense"); OutUnit = SkillPercent; break;
		case EIkkiSkillEffect::EvasionBuff: OutName = TEXT("\u00C9vasion"); OutUnit = SkillPercent; break;
		case EIkkiSkillEffect::FireRateBuff: OutName = TEXT("R\u00E9act du canon"); OutUnit = SkillPercent; break;
		case EIkkiSkillEffect::MultiMissile: OutName = TEXT("Salves par tir"); break;
		case EIkkiSkillEffect::Turret:
		case EIkkiSkillEffect::GroundBombs:
		case EIkkiSkillEffect::AirBombs: OutName = TEXT("D\u00E9g\u00E2ts en plus"); OutUnit = SkillPercent; break;
		case EIkkiSkillEffect::Mines: OutName = TEXT("D\u00E9g\u00E2ts par mine"); break;
		case EIkkiSkillEffect::BackJump: OutName = TEXT("Recul"); OutUnit = TEXT("m"); break;
		case EIkkiSkillEffect::Taunt: OutName = TEXT("Rayon"); OutUnit = TEXT("m"); break;
		default: break;
		}
	}

	/** Nom de la colonne Nombre selon l'effet. */
	const TCHAR* GetSkillCountName(EIkkiSkillEffect Effect)
	{
		switch (Effect)
		{
		case EIkkiSkillEffect::GroundBombs:
		case EIkkiSkillEffect::AirBombs: return TEXT("Munitions en plus");
		case EIkkiSkillEffect::Mines: return TEXT("Mines");
		case EIkkiSkillEffect::Dome: return TEXT("Rayon en m");
		default: return TEXT("Nombre");
		}
	}

	const FIkkiStatBar* FindSkillBar(const TArray<FIkkiStatBar>& Bars, const FString& Name)
	{
		return Bars.FindByPredicate([&Name](const FIkkiStatBar& Bar) { return Bar.Name == Name; });
	}
}

TArray<FIkkiStatBar> IkkiSkillComparison::MakeBars(const FIkkiSkillDefinition& Skill)
{
	TArray<FIkkiStatBar> Bars;
	auto Add = [&Bars](const FString& Name, float Value, const FString& Unit, bool bLowerIsBetter = false)
	{
		// Une colonne vide ne sert pas à cette compétence.
		if (Value > 0.f && !Name.IsEmpty())
		{
			FIkkiStatBar& Bar = Bars.AddDefaulted_GetRef();
			Bar.Name = Name;
			Bar.Value = Value;
			Bar.Unit = Unit;
			Bar.bLowerIsBetter = bLowerIsBetter;
		}
	};
	FString PowerName;
	FString PowerUnit;
	DescribeSkillPower(Skill.Effect, PowerName, PowerUnit);
	Add(GetSkillCountName(Skill.Effect), static_cast<float>(Skill.Count), FString());
	Add(PowerName, Skill.Power, PowerUnit);
	Add(TEXT("Pr\u00E9cision"), Skill.Precision, SkillPercent);
	Add(TEXT("P\u00E9n\u00E9tration"), Skill.Pierce, SkillPercent);
	Add(TEXT("Dur\u00E9e"), Skill.Duration, TEXT("s"));
	Add(TEXT("Recharge"), Skill.Cooldown, TEXT("s"), true);
	Add(TEXT("Co\u00FBt en Flux"), Skill.FluxCost, Skill.IsToggle() ? TEXT("/s") : TEXT(""), true);
	return Bars;
}

FIkkiStatBarSheet IkkiSkillComparison::Make(const UGameInstance* GameInstance, const FIkkiSkillDefinition& Skill, int32 OwnedRank)
{
	FIkkiStatBarSheet Sheet;
	Sheet.Title = TEXT("Effet");
	Sheet.ValueTitle = IkkiLevelText::Make(Skill.Rank);
	Sheet.Bars = MakeBars(Skill);

	const UIkkiSkillCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	const FIkkiSkillDefinition* Own = Catalog ? Catalog->FindRank(Skill.Id, OwnedRank) : nullptr;
	Sheet.Caption = Skill.bSoon ? FString(TEXT("Pas encore dans le jeu : chiffres provisoires"))
		: Own ? FString::Printf(TEXT("Compar\u00E9 au %s que tu as"), *IkkiLevelText::Make(Own->Rank))
		: FString(TEXT("Tu n'as pas encore cette comp\u00E9tence"));

	TArray<const FIkkiSkillDefinition*> Ranks;
	if (Catalog)
	{
		Catalog->GetRanks(Skill.Id, Ranks);
	}
	const bool bShowLast = !Ranks.IsEmpty() && Ranks.Last()->Rank > Skill.Rank;
	Sheet.ExtraTitle = bShowLast ? IkkiLevelText::Make(Ranks.Last()->Rank) : FString();

	const TArray<FIkkiStatBar> OwnBars = Own ? MakeBars(*Own) : TArray<FIkkiStatBar>();
	for (FIkkiStatBar& Bar : Sheet.Bars)
	{
		if (const FIkkiStatBar* OwnBar = FindSkillBar(OwnBars, Bar.Name))
		{
			Bar.Own = OwnBar->Value;
		}
		for (const FIkkiSkillDefinition* Rank : Ranks)
		{
			const TArray<FIkkiStatBar> RankBars = MakeBars(*Rank);
			const FIkkiStatBar* RankBar = FindSkillBar(RankBars, Bar.Name);
			if (!RankBar)
			{
				continue;
			}
			Bar.Range.Include(RankBar->Value);
			if (bShowLast && Rank == Ranks.Last())
			{
				Bar.Extra = IkkiNumberText::Make(RankBar->Value);
			}
		}
	}
	return Sheet;
}
