#include "UI/Skills/IkkiMasteryInfo.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Data/IkkiItemDefinition.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/GameInstance.h"
#include "Mastery/IkkiMasteries.h"
#include "Mastery/IkkiMasteryCatalog.h"
#include "Skills/IkkiSkillCatalog.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiInfoCard.h"

namespace
{
	/** Ce que règle la Puissance de la compétence qui partage cette maîtrise. */
	FString GetMasteryPowerName(const UGameInstance& GameInstance, const FIkkiMasteryDefinition& Mastery)
	{
		const UIkkiSkillCatalog* Skills = GameInstance.GetSubsystem<UIkkiSkillCatalog>();
		const FIkkiSkillDefinition* Skill = Skills && !Mastery.SkillIds.IsEmpty() ? Skills->FindRank(Mastery.SkillIds[0], 1) : nullptr;
		if (Skill && Skill->Effect == EIkkiSkillEffect::AttackBuff && Mastery.SkillIds.Num() > 1)
		{
			return TEXT("Puissance des buffs"); // Partagée par plusieurs buffs différents.
		}
		switch (Skill ? Skill->Effect : EIkkiSkillEffect::None)
		{
		case EIkkiSkillEffect::DefenseBuff: return TEXT("D\u00E9fense");
		case EIkkiSkillEffect::EvasionBuff: return TEXT("\u00C9vasion");
		case EIkkiSkillEffect::Shield: return TEXT("Points du bouclier");
		case EIkkiSkillEffect::Repair:
		case EIkkiSkillEffect::ShieldRepair: return TEXT("Vie et bouclier rendus");
		case EIkkiSkillEffect::AttackBuff:
		case EIkkiSkillEffect::Mines:
		case EIkkiSkillEffect::GroundBombs:
		case EIkkiSkillEffect::AirBombs:
		case EIkkiSkillEffect::Turret: return TEXT("D\u00E9g\u00E2ts");
		default: return TEXT("Puissance");
		}
	}

	/** Une ligne par bonus de cette maîtrise à ce niveau. Un bonus qu'elle n'a pas n'est pas montré ; pas encore gagné : 0 %. */
	void AddMasteryLines(const UIkkiMasteryCatalog& Catalog, const FIkkiMasteryDefinition& Mastery, const FString& PowerName, int32 Level,
		const FString& Suffix, const FLinearColor& Color, TArray<FIkkiInfoLine>& OutLines)
	{
		const FIkkiMasteryBonus Bonus = Catalog.GetBonus(Mastery, Level);
		auto AddLine = [&](const FString& Name, float Value, float AtMaximum, bool bReduces)
		{
			if (AtMaximum == 0.f)
			{
				return;
			}
			FIkkiInfoLine& Line = OutLines.AddDefaulted_GetRef();
			Line.Name = Name + Suffix;
			Line.Value = IkkiNumberText::WithUnit(Value == 0.f ? FString(TEXT("0")) : IkkiNumberText::MakeSigned(bReduces ? -Value : Value), TEXT("%"));
			Line.ValueColor = Value == 0.f ? IkkiUiStyle::TextDim() : Color;
		};
		AddLine(PowerName, Bonus.Power, Mastery.AtMaximum.Power, false);
		AddLine(PowerName, Bonus.PowerPercent, Mastery.AtMaximum.PowerPercent, false);
		AddLine(TEXT("D\u00E9g\u00E2ts"), Bonus.Damage, Mastery.AtMaximum.Damage, false);
		AddLine(TEXT("Dur\u00E9e"), Bonus.Duration, Mastery.AtMaximum.Duration, false);
		AddLine(TEXT("Recharge"), Bonus.Cooldown, Mastery.AtMaximum.Cooldown, true);
		AddLine(TEXT("Flux consomm\u00E9"), Bonus.Flux, Mastery.AtMaximum.Flux, true);
	}
}

TOptional<FIkkiInfoCard> IkkiMasteryInfo::Make(const UGameInstance& GameInstance, FName MasteryId)
{
	const UIkkiMasteryCatalog* Catalog = GameInstance.GetSubsystem<UIkkiMasteryCatalog>();
	const UIkkiMasteries* Masteries = GameInstance.GetSubsystem<UIkkiMasteries>();
	const FIkkiMasteryDefinition* Mastery = Catalog ? Catalog->Find(MasteryId) : nullptr;
	if (!Mastery || !Masteries)
	{
		return TOptional<FIkkiInfoCard>();
	}
	const int32 Level = Masteries->GetLevel(MasteryId);
	const int32 MaxLevel = Catalog->GetMaxLevel();
	const FString PowerName = GetMasteryPowerName(GameInstance, *Mastery);

	FIkkiInfoCard Info;
	Info.Key = MasteryId.ToString() + FString::FromInt(Level);
	Info.Title = Mastery->Name;
	Info.Subtitle = FString::Printf(TEXT("Ma\u00EEtrise %s\nPour : %s"), *IkkiLevelText::Make(Level), *IkkiAircraftClass::DescribeClasses(Mastery->AircraftClasses));
	Info.IconName = Mastery->Icon;
	Info.IconColor = Mastery->Color;
	Info.IconLetters = SIkkiItemSlot::MakeShortName(Mastery->Name, Mastery->Letters);
	AddMasteryLines(*Catalog, *Mastery, PowerName, Level, FString(), IkkiUiStyle::Gain(), Info.Lines);
	if (Level < MaxLevel)
	{
		AddMasteryLines(*Catalog, *Mastery, PowerName, MaxLevel, TEXT(" au ") + IkkiLevelText::Make(MaxLevel), IkkiUiStyle::Text(), Info.Lines);
	}
	Info.Description = Mastery->Description;
	return Info;
}
