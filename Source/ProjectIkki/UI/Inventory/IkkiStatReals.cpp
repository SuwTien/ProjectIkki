#include "UI/Inventory/IkkiStatReals.h"

#include "Data/IkkiBoostSettings.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiFlightSettings.h"
#include "Data/IkkiMissileSettings.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Mastery/IkkiMasteryEffects.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Inventory/IkkiStatSumInput.h"
#include "UI/Kit/IkkiInfoCard.h"

namespace
{
	/** Avion, points du pilote, bonus des pièces qui vont à l'avion et buffs en cours, comme UIkkiSkillComponent::ComputeStats. */
	float GetStatSumAircraft(const FIkkiStatSumInput& Input, EIkkiStat Stat)
	{
		const int32 Index = static_cast<int32>(Stat);
		const int32 Points = Input.Loadout.StatPoints.IsValidIndex(Index) ? Input.Loadout.StatPoints[Index] : 0;
		float Total = Input.GameInstance.GetSubsystem<UIkkiShipSheets>()->GetStatValue(Input.Loadout.GetShipId(), Stat, Points) + Input.Equipment.Aircraft.Get(Stat);
		for (const FIkkiActiveBuff& Buff : Input.Buffs)
		{
			Total += Input.GetBuff(Buff, Stat);
		}
		return Total;
	}

	/** Écrit « (138) (+15 %) » à côté de cette ligne ; rien si le bonus est nul. */
	void SetStatSumReal(FIkkiInfoLine* Line, const FString& Real, const FString& Bonus, float Change, bool bBetter)
	{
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

	FIkkiInfoLine* FindStatSumLine(FIkkiInfoCard& Info, const FString& Name)
	{
		return Info.Lines.FindByPredicate([&Name](const FIkkiInfoLine& Line) { return Line.Name == Name; });
	}

	/** La ligne ou la case de tableau de cet effet, ou nullptr. */
	FIkkiInfoLine* FindStatSumLine(FIkkiInfoCard& Info, const FIkkiItemEffect& Effect)
	{
		if (Effect.Column.IsEmpty())
		{
			return FindStatSumLine(Info, Effect.Name);
		}
		FIkkiInfoRow* Row = Info.TableRows.FindByPredicate([&Effect](const FIkkiInfoRow& Candidate) { return Candidate.Name == Effect.Name; });
		const int32 Column = Info.TableColumns.IndexOfByKey(Effect.Column);
		return Row && Row->Cells.IsValidIndex(Column) ? &Row->Cells[Column] : nullptr;
	}

	/** Un effet qui gagne ou perd Percent % ; bAdded = Percent s'ajoute (probabilité) au lieu de multiplier. */
	void SetEffectReal(FIkkiInfoCard& Info, const FIkkiItemEffect& Effect, float Percent, bool bAdded = false)
	{
		const float Value = bAdded ? Effect.Value + Percent : Effect.Value * (1.f + Percent / 100.f);
		SetStatSumReal(FindStatSumLine(Info, Effect), IkkiNumberText::WithUnit(IkkiNumberText::Make(Value), Effect.Unit),
			MakeStatSumPercent(Percent, true), Percent, (Percent > 0.f) != Effect.bLowerIsBetter);
	}

	/** Écart en % entre deux valeurs. */
	float GetStatSumChange(float From, float To)
	{
		return From > 0.f ? (To / From - 1.f) * 100.f : 0.f;
	}

	/** Valeurs réelles d'une arme, calculées par les mêmes fonctions qu'en vol. Interval = temps entre deux tirs de ces réglages. */
	template <typename TSettings>
	void SetWeaponReals(FIkkiInfoCard& Info, const FIkkiStatSumInput& Input, const FIkkiBonusTotals& Weapon, float TSettings::* Interval)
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
		auto SetReal = [&Info, &Effects](EIkkiBonusStat Stat, float Percent, bool bAdded)
		{
			if (const FIkkiItemEffect* Effect = IkkiItemEffects::FindImproved(Effects, Stat))
			{
				SetEffectReal(Info, *Effect, Percent, bAdded);
			}
		};
		SetReal(EIkkiBonusStat::Attack, Attack, false);
		SetReal(EIkkiBonusStat::Precision, Real.HitChance - Base.HitChance, true);
		SetReal(EIkkiBonusStat::FireRate, GetStatSumChange(Base.*Interval, Real.*Interval), false);
		SetReal(EIkkiBonusStat::Range, GetStatSumChange(Base.Range, Real.Range), false);
		SetReal(EIkkiBonusStat::Angle, GetStatSumChange(Base.AimHalfAngle, Real.AimHalfAngle), false);
	}

	/** Valeurs réelles des huit stats d'un vaisseau, avec les points du pilote et toutes les pièces. */
	void SetShipReals(FIkkiInfoCard& Info, const FIkkiStatSumInput& Input)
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
			SetStatSumReal(FindStatSumLine(Info, Definition.Name), IkkiNumberText::WithUnit(IkkiNumberText::Make(Real * Definition.ShownSign), Definition.Unit),
				IkkiNumberText::WithUnit(IkkiNumberText::MakeSigned(Change * Definition.ShownSign), Definition.Unit), Change, Change > 0.f);
		}
		auto SetPercent = [&Info, &Input](const TCHAR* Name, float Base, EIkkiBonusStat Stat)
		{
			const float Bonus = Input.Equipment.Aircraft.Get(Stat);
			SetStatSumReal(FindStatSumLine(Info, FString(Name)), MakeStatSumPercent(Base + Bonus, false), MakeStatSumPercent(Bonus, true), Bonus, Bonus > 0.f);
		};
		SetPercent(TEXT("Vitesse"), Sheet.Speed, EIkkiBonusStat::Speed);
		SetPercent(TEXT("Maniabilit\u00E9"), Sheet.Handling, EIkkiBonusStat::Handling);
	}

	/** Valeurs réelles d'un moteur ou d'un radar, comme dans UIkkiLoadoutComponent::ApplyLoadout. */
	void SetPartReals(FIkkiInfoCard& Info, const FIkkiStatSumInput& Input)
	{
		const FIkkiShipSheet& Sheet = Input.GameInstance.GetSubsystem<UIkkiShipSheets>()->Get(Input.Loadout.GetShipId());
		const FIkkiBonusTotals& Bonuses = Input.Equipment.Aircraft;
		const TArray<FIkkiItemEffect> Effects = IkkiItemEffects::GetEffects(Input.Item);
		if (Input.Item.Type == EIkkiItemType::Electronics)
		{
			for (const FIkkiItemEffect& Effect : Effects)
			{
				SetEffectReal(Info, Effect, Bonuses.Get(EIkkiBonusStat::Range));
			}
			return;
		}
		// Le tableau : la colonne des vitesses, puis celle des angles.
		const float Percents[] = { Sheet.Speed - 100.f + Bonuses.Get(EIkkiBonusStat::Speed), Sheet.Handling - 100.f + Bonuses.Get(EIkkiBonusStat::Handling) };
		for (const FIkkiItemEffect& Effect : Effects)
		{
			const int32 Column = Effect.Column.IsEmpty() ? INDEX_NONE : Info.TableColumns.IndexOfByKey(Effect.Column);
			if (Column == 0 || Column == 1)
			{
				SetEffectReal(Info, Effect, Percents[Column]);
			}
		}
		// La réserve de boost : la maîtrise du pilote.
		FIkkiFlightSettings Flight;
		FIkkiBoostSettings Base;
		IkkiItemEffects::SetEngine(Input.Item, Flight, Base);
		FIkkiBoostSettings Real = Base;
		IkkiMasteryEffects::Improve(Input.GameInstance, Input.Loadout, Real);
		const float Changes[] = { GetStatSumChange(Base.MaxReserve, Real.MaxReserve),
			GetStatSumChange(Base.MaxReserve / Base.RechargeRate, Real.MaxReserve / Real.RechargeRate) };
		int32 Line = 0;
		for (const FIkkiItemEffect& Effect : Effects)
		{
			if (Effect.Column.IsEmpty() && Line < 2)
			{
				SetEffectReal(Info, Effect, Changes[Line++]); // Durée du boost, puis sa recharge.
			}
		}
	}
}

void IkkiStatReals::Fill(FIkkiInfoCard& Info, const FIkkiStatSumInput& Input)
{
	switch (Input.Item.Type)
	{
	case EIkkiItemType::Cannon: SetWeaponReals<FIkkiCannonSettings>(Info, Input, Input.Equipment.Cannon, &FIkkiCannonSettings::FireInterval); break;
	case EIkkiItemType::Missile: SetWeaponReals<FIkkiMissileSettings>(Info, Input, Input.Equipment.Missile, &FIkkiMissileSettings::Cooldown); break;
	case EIkkiItemType::Ship: SetShipReals(Info, Input); break;
	default: SetPartReals(Info, Input); break;
	}
}
