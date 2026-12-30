#include "UI/Inventory/IkkiStatSums.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiMissileSettings.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiLoadout.h"
#include "Inventory/IkkiShipSheets.h"
#include "Mastery/IkkiMasteryEffects.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiOwnedSkillSet.h"
#include "UI/Kit/IkkiInfoCard.h"

namespace
{
	/** Tout ce qu'il faut pour additionner les stats d'une pièce. */
	struct FStatSumInput
	{
		const UGameInstance& GameInstance;
		const FIkkiItemDefinition& Item;
		/** Le pilote et son avion, avec cette pièce montée. */
		FIkkiLoadout Loadout;
		FIkkiOwnedSkillSet Skills;
		/** Bonus de toutes les pièces, et ceux de cette pièce part par part. */
		FIkkiEquipmentBonuses Equipment;
		FIkkiBonusParts Own;

		bool IsWeapon() const { return Item.Type != EIkkiItemType::Ship; }
	};

	FString MakeStatSumPercent(float Value, bool bSigned)
	{
		return IkkiNumberText::WithUnit(bSigned ? IkkiNumberText::MakeSigned(Value) : IkkiNumberText::Make(Value), TEXT("%"));
	}

	/** Ajoute une provenance, si elle rapporte quelque chose, et renvoie sa valeur. */
	float AddStatSumSource(TArray<FIkkiInfoLine>& Lines, const FString& Name, float Value, const FLinearColor& Color)
	{
		if (!FMath::IsNearlyZero(Value))
		{
			FIkkiInfoLine& Line = Lines.Add_GetRef({ Name, MakeStatSumPercent(Value, true) });
			Line.ValueColor = Color;
		}
		return Value;
	}

	/** Ce qu'une compétence ajoute à cette stat tant qu'elle dure (même partage que UIkkiSkillComponent::ComputeStats). */
	float GetStatSumBuff(const FIkkiSkillDefinition& Skill, EIkkiStat Stat)
	{
		switch (Skill.Effect)
		{
		case EIkkiSkillEffect::AttackBuff: return Stat == EIkkiStat::Attack ? Skill.GetPower() : Stat == EIkkiStat::Precision ? Skill.Precision : 0.f;
		case EIkkiSkillEffect::DefenseBuff: return Stat == EIkkiStat::Defense ? Skill.GetPower() : 0.f;
		case EIkkiSkillEffect::EvasionBuff: return Stat == EIkkiStat::Evasion ? Skill.GetPower() : 0.f;
		default: return 0.f;
		}
	}

	/** L'addition d'une stat. Même calcul qu'en vol : UIkkiLoadoutComponent::ApplyLoadout et UIkkiSkillComponent::ComputeStats. */
	TArray<FIkkiInfoLine> MakeStatSum(const FStatSumInput& Input, EIkkiStat Stat, const FString& Name)
	{
		const UIkkiShipSheets& Sheets = *Input.GameInstance.GetSubsystem<UIkkiShipSheets>();
		const FIkkiStatDefinition& Definition = Input.GameInstance.GetSubsystem<UIkkiProgressionRules>()->GetStat(Stat);
		const FName ShipId = Input.Loadout.GetShipId();
		const FIkkiShipSheet& Sheet = Sheets.Get(ShipId);
		const int32 Index = static_cast<int32>(Stat);
		const int32 Points = Input.Loadout.StatPoints.IsValidIndex(Index) ? Input.Loadout.StatPoints[Index] : 0;
		const EIkkiBonusStat BonusStat = static_cast<EIkkiBonusStat>(Index);
		const bool bDamage = Stat == EIkkiStat::Attack;

		TArray<FIkkiInfoLine> Sources;
		if (Input.IsWeapon())
		{
			Sources.Add({ TEXT("Arme"), bDamage ? IkkiNumberText::Make(Input.Item.Value) : MakeStatSumPercent(Input.Item.Weapon.HitChance, false) });
		}
		// Aircraft : ce qui compte dans le plafond de la stat ; Weapon : ce qui reste à l'arme.
		float Aircraft = AddStatSumSource(Sources, TEXT("Avion"), Sheet.GetBase(Stat), IkkiUiStyle::Text());
		Aircraft += AddStatSumSource(Sources, FString::Printf(TEXT("Tes %d points, x%s sur cet avion"), Points, *IkkiNumberText::Make(Sheet.GetCoefficient(Stat))),
			Sheets.GetPointsBonus(ShipId, Stat, Points), IkkiUiStyle::Pilot());

		float Own = AddStatSumSource(Sources, TEXT("Enchantements"), Input.Own.Enchants.Get(BonusStat), IkkiUiStyle::Gain());
		Own += AddStatSumSource(Sources, FString::Printf(TEXT("Pr\u00E9fixe : %s"), *Input.Own.PrefixName), Input.Own.Prefix.Get(BonusStat), IkkiUiStyle::Gain());
		Own += AddStatSumSource(Sources, FString::Printf(TEXT("Suffixe : %s"), *Input.Own.SuffixName), Input.Own.Suffix.Get(BonusStat), IkkiUiStyle::Gain());
		const float Others = Input.Equipment.Aircraft.Get(BonusStat) - (Input.IsWeapon() ? 0.f : Own);
		Aircraft += AddStatSumSource(Sources, TEXT("Autres pi\u00E8ces"), Others, IkkiUiStyle::Gain());

		float Weapon = 0.f;
		(Input.IsWeapon() ? Weapon : Aircraft) += Own;
		if (Input.IsWeapon() && bDamage)
		{
			Weapon += AddStatSumSource(Sources, TEXT("Ma\u00EEtrise de l'arme"),
				IkkiMasteryEffects::GetWeaponAttack(Input.GameInstance, Input.Loadout, &Input.Item), IkkiUiStyle::Pilot());
		}

		// La précision n'a pas de plafond en vol : au-dessus de 100 %, elle fait toucher plus loin.
		const bool bLimited = Stat != EIkkiStat::Precision;
		auto MakeTotal = [&](const FString& TotalName, float AircraftValue)
		{
			const float Percent = (bLimited ? Definition.Limit(AircraftValue) : AircraftValue) + Weapon;
			FIkkiInfoLine Line{ TotalName, bDamage ? IkkiNumberText::Make(Input.Item.Value * (1.f + Percent / 100.f))
				: MakeStatSumPercent(Percent + (Input.IsWeapon() ? Input.Item.Weapon.HitChance : 0.f), false) };
			Line.bTotal = true;
			return Line;
		};
		auto AddExcess = [&](TArray<FIkkiInfoLine>& Lines, float AircraftValue)
		{
			if (bLimited)
			{
				AddStatSumSource(Lines, FString::Printf(TEXT("Perdu, plafond de %s %%"), *IkkiNumberText::Make(Definition.Maximum)),
					Definition.Limit(AircraftValue) - AircraftValue, IkkiUiStyle::Loss());
			}
		};

		TArray<FIkkiInfoLine> Lines{ MakeTotal(Name, Aircraft) };
		Lines.Append(Sources);
		AddExcess(Lines, Aircraft);

		// Les buffs que le pilote a achetés, tous lancés en même temps.
		TArray<FIkkiInfoLine> BuffLines;
		float Buffed = Aircraft;
		for (const FName SkillId : Input.Loadout.SkillIds)
		{
			const FIkkiSkillDefinition* Skill = Input.Skills.Find(SkillId);
			if (Skill && !Skill->bSoon)
			{
				Buffed += AddStatSumSource(BuffLines, FString::Printf(TEXT("Buff %s, %s s"), *Skill->Name, *IkkiNumberText::Make(Skill->Duration)),
					GetStatSumBuff(*Skill, Stat), IkkiUiStyle::Pilot());
			}
		}
		if (!BuffLines.IsEmpty())
		{
			Lines.Add(MakeTotal(TEXT("Avec tes buffs"), Buffed));
			Lines.Append(BuffLines);
			AddExcess(Lines, Buffed);
		}
		return Lines;
	}

	/** Avion, points du pilote et bonus des pièces qui vont à l'avion, comme UIkkiLoadoutComponent::GetStatValue. */
	float GetStatSumAircraft(const FStatSumInput& Input, EIkkiStat Stat)
	{
		const int32 Index = static_cast<int32>(Stat);
		const int32 Points = Input.Loadout.StatPoints.IsValidIndex(Index) ? Input.Loadout.StatPoints[Index] : 0;
		return Input.GameInstance.GetSubsystem<UIkkiShipSheets>()->GetStatValue(Input.Loadout.GetShipId(), Stat, Points) + Input.Equipment.Aircraft.Get(Stat);
	}

	/** Écrit « (138) (+15 %) » à côté de cette ligne ; rien si le bonus est nul. */
	void SetStatSumReal(FIkkiInfoCard& Info, const FString& LineName, const FString& Real, const FString& Bonus, float Change, bool bBetter)
	{
		FIkkiInfoLine* Line = Info.Lines.FindByPredicate([&LineName](const FIkkiInfoLine& Candidate) { return Candidate.Name == LineName; });
		if (!Line)
		{
			return;
		}
		Line->Bonus.Reset();
		if (!FMath::IsNearlyZero(Change))
		{
			Line->Real = TEXT("(") + Real + TEXT(")");
			Line->Bonus = TEXT("(") + Bonus + TEXT(")");
			Line->BonusColor = bBetter ? IkkiUiStyle::Gain() : IkkiUiStyle::Loss();
		}
	}

	/** Valeurs réelles d'une arme, calculées par les mêmes fonctions qu'en vol. Interval = temps entre deux tirs de ces réglages. */
	template <typename TSettings>
	void SetWeaponReals(FIkkiInfoCard& Info, const FStatSumInput& Input, const FIkkiBonusTotals& Weapon, float TSettings::* Interval)
	{
		const UIkkiProgressionRules& Rules = *Input.GameInstance.GetSubsystem<UIkkiProgressionRules>();
		TSettings Base;
		IkkiItemEffects::SetWeapon(Input.Item, Base);
		TSettings Real = Base;
		IkkiItemEffects::AddWeaponBonuses(GetStatSumAircraft(Input, EIkkiStat::FireRate), Rules.GetStat(EIkkiStat::FireRate),
			GetStatSumAircraft(Input, EIkkiStat::Precision), Weapon, Real);
		const float Attack = Rules.GetStat(EIkkiStat::Attack).Limit(GetStatSumAircraft(Input, EIkkiStat::Attack)) + Real.AttackBonus
			+ IkkiMasteryEffects::GetWeaponAttack(Input.GameInstance, Input.Loadout, &Input.Item);

		const TArray<FIkkiItemEffect> Effects = IkkiItemEffects::GetEffects(Input.Item);
		// Percent : ce que la stat gagne ou perd ; bAdded = il s'ajoute (probabilité) au lieu de multiplier.
		auto SetReal = [&Info, &Effects](EIkkiBonusStat Stat, float Percent, bool bAdded)
		{
			if (const FIkkiItemEffect* Effect = IkkiItemEffects::FindImproved(Effects, Stat))
			{
				const float Value = bAdded ? Effect->Value + Percent : Effect->Value * (1.f + Percent / 100.f);
				SetStatSumReal(Info, Effect->Name, IkkiNumberText::WithUnit(IkkiNumberText::Make(Value), Effect->Unit),
					MakeStatSumPercent(Percent, true), Percent, (Percent > 0.f) != Effect->bLowerIsBetter);
			}
		};
		auto GetChange = [](float From, float To) { return From > 0.f ? (To / From - 1.f) * 100.f : 0.f; };
		SetReal(EIkkiBonusStat::Attack, Attack, false);
		SetReal(EIkkiBonusStat::Precision, Real.HitChance - Base.HitChance, true);
		SetReal(EIkkiBonusStat::FireRate, GetChange(Base.*Interval, Real.*Interval), false);
		SetReal(EIkkiBonusStat::Range, GetChange(Base.Range, Real.Range), false);
		SetReal(EIkkiBonusStat::Angle, GetChange(Base.AimHalfAngle, Real.AimHalfAngle), false);
	}

	/** Valeurs réelles des huit stats d'un vaisseau, avec les points du pilote et toutes les pièces. */
	void SetShipReals(FIkkiInfoCard& Info, const FStatSumInput& Input)
	{
		const UIkkiProgressionRules& Rules = *Input.GameInstance.GetSubsystem<UIkkiProgressionRules>();
		const FIkkiShipSheet& Sheet = Input.GameInstance.GetSubsystem<UIkkiShipSheets>()->Get(Input.Item.Id);
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			const EIkkiStat Stat = static_cast<EIkkiStat>(Index);
			const FIkkiStatDefinition& Definition = Rules.GetStat(Stat);
			const float Total = GetStatSumAircraft(Input, Stat);
			const float Real = Stat == EIkkiStat::Precision ? Total : Definition.Limit(Total);
			const float Change = Real - Sheet.GetBase(Stat);
			SetStatSumReal(Info, Definition.Name, IkkiNumberText::WithUnit(IkkiNumberText::Make(Real * Definition.ShownSign), Definition.Unit),
				IkkiNumberText::WithUnit(IkkiNumberText::MakeSigned(Change * Definition.ShownSign), Definition.Unit), Change, Change > 0.f);
		}
	}
}

void IkkiStatSums::Add(FIkkiInfoCard& Info, const UIkkiInventory& Inventory, const FIkkiItemDefinition& Item, const FIkkiItemBonuses& Bonuses)
{
	const bool bWeapon = Item.Type == EIkkiItemType::Cannon || Item.Type == EIkkiItemType::Missile;
	const int32 Slot = static_cast<int32>(Item.Type);
	TArray<FIkkiItemInstance> Equipped = Inventory.GetEquippedItems();
	if ((!bWeapon && Item.Type != EIkkiItemType::Ship) || !Equipped.IsValidIndex(Slot))
	{
		return;
	}
	Equipped[Slot] = FIkkiItemInstance(Item.Id, Bonuses);

	const UGameInstance& GameInstance = *Inventory.GetGameInstance();
	FStatSumInput Input{ GameInstance, Item, IkkiLocalLoadout::Make(GameInstance, Equipped) };
	const FIkkiItemDefinition* Ship = GameInstance.GetSubsystem<UIkkiItemCatalog>()->Find(Input.Loadout.GetShipId());
	if (!Ship)
	{
		return;
	}
	Input.Skills.Rebuild(GameInstance, Input.Loadout);
	Input.Equipment = IkkiItemBonusMath::SumEquipment(GameInstance, Equipped);
	Input.Own = IkkiItemBonusMath::Split(GameInstance, Item, Bonuses);

	if (bWeapon)
	{
		if (Item.Type == EIkkiItemType::Cannon)
		{
			SetWeaponReals<FIkkiCannonSettings>(Info, Input, Input.Equipment.Cannon, &FIkkiCannonSettings::FireInterval);
		}
		else
		{
			SetWeaponReals<FIkkiMissileSettings>(Info, Input, Input.Equipment.Missile, &FIkkiMissileSettings::Cooldown);
		}
		Info.SumsTitle = FString::Printf(TEXT("Sur ton avion : %s %s"), *Ship->Name, *IkkiLevelText::Make(Ship->Level));
		Info.Sums.Add(MakeStatSum(Input, EIkkiStat::Attack, TEXT("D\u00E9g\u00E2ts par munition")));
		Info.Sums.Add(MakeStatSum(Input, EIkkiStat::Precision, TEXT("Probabilit\u00E9 de toucher")));
		return;
	}
	SetShipReals(Info, Input);
	Info.SumsTitle = TEXT("Avec tes points et tes pi\u00E8ces");
	Info.Sums.Add(MakeStatSum(Input, EIkkiStat::Defense, TEXT("D\u00E9fense")));
	Info.Sums.Add(MakeStatSum(Input, EIkkiStat::Evasion, TEXT("\u00C9vasion")));
}
