#include "Inventory/IkkiItemEffects.h"

#include "Core/IkkiNumberText.h"
#include "Data/IkkiAimSettings.h"
#include "Data/IkkiBoostSettings.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiFlightSettings.h"
#include "Data/IkkiMissileSettings.h"

namespace
{
	constexpr float ItemEffectMToCm = 100.f;
	/** Part du temps entre deux tirs qui reste toujours, même si Stats.csv n'a pas de maximum. */
	constexpr float ItemEffectMinInterval = 0.1f;
	constexpr float ItemEffectKmhToCmPerSecond = 100000.f / 3600.f;

	FIkkiItemEffect MakeMainEffect(const TCHAR* Name, float Value, const FString& Unit)
	{
		FIkkiItemEffect Effect{ Name, Value, Unit };
		Effect.bMain = true;
		return Effect;
	}

	/** Le même effet, avec le bonus qui s'écrit à côté. */
	FIkkiItemEffect MakeImproved(FIkkiItemEffect Effect, EIkkiBonusStat Stat)
	{
		Effect.BonusStat = Stat;
		return Effect;
	}

	/** Début de la fiche d'une arme, le même pour un canon et un missile. */
	TArray<FIkkiItemEffect> MakeWeaponEffects(const TCHAR* DamageName, const FIkkiItemDefinition& Item)
	{
		FIkkiItemEffect Shots;
		Shots.Name = TEXT("Tirs");
		Shots.Text = FString::Printf(TEXT("%d x %d"), Item.Weapon.Shots, Item.Weapon.Rounds);
		return { Shots, MakeImproved(MakeMainEffect(DamageName, Item.Value, FString()), EIkkiBonusStat::Attack),
			MakeImproved({ TEXT("Probabilit\u00E9 de toucher"), Item.Weapon.HitChance, TEXT("%") }, EIkkiBonusStat::Precision) };
	}

	/** Réglages communs au canon et au missile. */
	template <typename TSettings>
	void SetCommonWeapon(const FIkkiItemDefinition& Item, TSettings& Settings)
	{
		Settings.Shots = Item.Weapon.Shots;
		Settings.Rounds = Item.Weapon.Rounds;
		Settings.Damage = Item.Value;
		Settings.HitChance = Item.Weapon.HitChance;
		Settings.Range = Item.Weapon.Range * ItemEffectMToCm;
		Settings.AimHalfAngle = Item.Weapon.Angle;
	}

	/** Bonus communs au canon et au missile ; Interval = temps entre deux tirs. */
	template <typename TSettings>
	void AddCommonBonuses(float FireRate, const FIkkiStatDefinition& FireRateStat, float Precision, const FIkkiBonusTotals& Weapon, TSettings& Settings, float& Interval)
	{
		Interval *= FMath::Max(ItemEffectMinInterval, 1.f - FireRateStat.Limit(FireRate + Weapon.Get(EIkkiBonusStat::FireRate)) / 100.f);
		Settings.HitChance += Precision + Weapon.Get(EIkkiBonusStat::Precision);
		Settings.AimHalfAngle *= 1.f + Weapon.Get(EIkkiBonusStat::Angle) / 100.f;
		Settings.Range *= 1.f + Weapon.Get(EIkkiBonusStat::Range) / 100.f;
		Settings.AttackBonus = Weapon.Get(EIkkiBonusStat::Attack);
	}
}

void IkkiItemEffects::Apply(const FIkkiItemDefinition& Item, FIkkiLoadoutStats& Stats)
{
	switch (Item.Type)
	{
	case EIkkiItemType::Cannon:
		Stats.CannonDamage = Item.Value;
		break;
	case EIkkiItemType::Missile:
		Stats.MissileDamage = Item.Value;
		break;
	default:
		break;
	}
}

void IkkiItemEffects::SetWeapon(const FIkkiItemDefinition& Item, FIkkiCannonSettings& Settings)
{
	SetCommonWeapon(Item, Settings);
	Settings.FireInterval = 1.f / Item.Weapon.FireRate;
}

void IkkiItemEffects::SetWeapon(const FIkkiItemDefinition& Item, FIkkiMissileSettings& Settings)
{
	SetCommonWeapon(Item, Settings);
	Settings.Cooldown = Item.Weapon.Reload;
	Settings.Speed = Item.Weapon.Speed * ItemEffectKmhToCmPerSecond;
	Settings.TurnRate = Item.Weapon.TurnRate;
	Settings.BlastRadius = Item.Weapon.BlastRadius * ItemEffectMToCm;
}

void IkkiItemEffects::AddWeaponBonuses(float FireRate, const FIkkiStatDefinition& FireRateStat, float Precision, const FIkkiBonusTotals& Weapon, FIkkiCannonSettings& Settings)
{
	AddCommonBonuses(FireRate, FireRateStat, Precision, Weapon, Settings, Settings.FireInterval);
}

void IkkiItemEffects::AddWeaponBonuses(float FireRate, const FIkkiStatDefinition& FireRateStat, float Precision, const FIkkiBonusTotals& Weapon, FIkkiMissileSettings& Settings)
{
	AddCommonBonuses(FireRate, FireRateStat, Precision, Weapon, Settings, Settings.Cooldown);
}

void IkkiItemEffects::SetEngine(const FIkkiItemDefinition& Item, FIkkiFlightSettings& Flight, FIkkiBoostSettings& Boost)
{
	const FIkkiEngineStats& Engine = Item.Engine;
	Flight.SlowSpeed = Engine.SlowSpeed * ItemEffectKmhToCmPerSecond;
	Flight.NormalSpeed = Item.Value * ItemEffectKmhToCmPerSecond;
	Flight.FastSpeed = Engine.FastSpeed * ItemEffectKmhToCmPerSecond;
	Boost.BoostSpeed = Engine.BoostSpeed * ItemEffectKmhToCmPerSecond;
	Flight.SlowTurnRate = Engine.SlowTurn;
	Flight.NormalTurnRate = Engine.NormalTurn;
	Flight.FastTurnRate = Engine.FastTurn;
	Flight.BoostTurnRate = Engine.BoostTurn;
	Boost.MaxReserve = Engine.BoostTime;
	Boost.RechargeRate = Engine.BoostTime / Engine.BoostReload;
}

void IkkiItemEffects::SetRadar(const FIkkiItemDefinition& Item, FIkkiAimSettings& Aim)
{
	Aim.CannonRange = Item.Radar.CannonRange * ItemEffectMToCm;
	Aim.MissileRange = Item.Radar.MissileRange * ItemEffectMToCm;
}

void IkkiItemEffects::AddRadarBonus(float RangePercent, FIkkiAimSettings& Aim)
{
	Aim.CannonRange *= 1.f + RangePercent / 100.f;
	Aim.MissileRange *= 1.f + RangePercent / 100.f;
}

FString FIkkiItemEffect::GetValueText() const
{
	if (!Text.IsEmpty())
	{
		return Text;
	}
	const FString Number = bBonus ? IkkiNumberText::MakeSigned(Value) : IkkiNumberText::Make(Value);
	return IkkiNumberText::WithUnit(Number, Unit);
}

TArray<FIkkiItemEffect> IkkiItemEffects::GetEffects(const FIkkiItemDefinition& Item)
{
	switch (Item.Type)
	{
	case EIkkiItemType::Cannon:
	{
		TArray<FIkkiItemEffect> Effects = MakeWeaponEffects(TEXT("D\u00E9g\u00E2ts"), Item);
		// Un temps, comme la recharge des missiles : la réact le réduit.
		Effects.Add(MakeImproved({ TEXT("Temps entre deux tirs"), 1000.f / Item.Weapon.FireRate, TEXT("ms"), false, true }, EIkkiBonusStat::FireRate));
		Effects.Add(MakeImproved({ TEXT("Port\u00E9e"), Item.Weapon.Range, TEXT("m") }, EIkkiBonusStat::Range));
		Effects.Add(MakeImproved({ TEXT("Angle de vis\u00E9e"), Item.Weapon.Angle, TEXT("\u00B0") }, EIkkiBonusStat::Angle));
		return Effects;
	}
	case EIkkiItemType::Missile:
	{
		TArray<FIkkiItemEffect> Effects = MakeWeaponEffects(TEXT("D\u00E9g\u00E2ts par munition"), Item);
		Effects.Add(MakeImproved({ TEXT("Temps de recharge"), Item.Weapon.Reload, TEXT("s"), false, true }, EIkkiBonusStat::FireRate));
		Effects.Add({ TEXT("Vitesse du missile"), Item.Weapon.Speed, TEXT("km/h") });
		const bool bGuided = Item.Weapon.TurnRate > 0.f;
		FIkkiItemEffect& Turn = Effects.Add_GetRef(FIkkiItemEffect{ TEXT("Angle de braquage max"), Item.Weapon.TurnRate, TEXT("\u00B0/s") });
		Turn.Text = bGuided ? FString() : FString(TEXT("tout droit"));
		Effects.Add(MakeImproved({ bGuided ? TEXT("Port\u00E9e de poursuite") : TEXT("Port\u00E9e"), Item.Weapon.Range, TEXT("m") }, EIkkiBonusStat::Range));
		Effects.Add(MakeImproved({ TEXT("Angle d'acquisition"), Item.Weapon.Angle, TEXT("\u00B0") }, EIkkiBonusStat::Angle));
		if (Item.Weapon.BlastRadius > 0.f)
		{
			Effects.Add({ bGuided ? TEXT("Explosion en bombardement") : TEXT("Rayon d'explosion"), Item.Weapon.BlastRadius, TEXT("m") });
		}
		return Effects;
	}
	case EIkkiItemType::Engine:
	{
		// Une ligne du tableau : la vitesse, puis l'angle dont on tourne à cette vitesse.
		TArray<FIkkiItemEffect> Effects;
		auto AddRow = [&Effects](const TCHAR* Name, float Speed, float Turn)
		{
			FIkkiItemEffect& SpeedCell = Effects.Add_GetRef(FIkkiItemEffect{ Name, Speed, TEXT("km/h") });
			SpeedCell.Column = TEXT("Vitesse");
			FIkkiItemEffect& TurnCell = Effects.Add_GetRef(FIkkiItemEffect{ Name, Turn, TEXT("\u00B0/s") });
			TurnCell.Column = TEXT("Angle");
		};
		AddRow(TEXT("Bas"), Item.Engine.SlowSpeed, Item.Engine.SlowTurn);
		AddRow(TEXT("Normal"), Item.Value, Item.Engine.NormalTurn);
		Effects[Effects.Num() - 2].bMain = true; // La vitesse normale.
		Effects[Effects.Num() - 2].BonusStat = EIkkiBonusStat::Speed;
		Effects[Effects.Num() - 1].BonusStat = EIkkiBonusStat::Handling;
		AddRow(TEXT("Haut"), Item.Engine.FastSpeed, Item.Engine.FastTurn);
		AddRow(TEXT("Boost"), Item.Engine.BoostSpeed, Item.Engine.BoostTurn);
		Effects.Add({ TEXT("Dur\u00E9e du boost"), Item.Engine.BoostTime, TEXT("s") });
		Effects.Add({ TEXT("Recharge du boost"), Item.Engine.BoostReload, TEXT("s"), false, true });
		return Effects;
	}
	case EIkkiItemType::Electronics:
	{
		// Un petit tableau, comme le moteur : le bonus de portée, commun aux deux, s'écrit sur sa propre ligne.
		TArray<FIkkiItemEffect> Effects;
		Effects.Add(MakeImproved({ TEXT("Radar, canon"), Item.Radar.CannonRange, TEXT("m") }, EIkkiBonusStat::Range));
		Effects.Add(MakeImproved({ TEXT("Radar, missiles"), Item.Radar.MissileRange, TEXT("m") }, EIkkiBonusStat::Range));
		for (FIkkiItemEffect& Effect : Effects)
		{
			Effect.Column = TEXT("Port\u00E9e");
		}
		return Effects;
	}
	default: return {};
	}
}

const FIkkiItemEffect* IkkiItemEffects::FindImproved(const TArray<FIkkiItemEffect>& Effects, EIkkiBonusStat Stat)
{
	return Effects.FindByPredicate([Stat](const FIkkiItemEffect& Effect) { return Effect.BonusStat.IsSet() && Effect.BonusStat.GetValue() == Stat; });
}

FString IkkiItemEffects::GetEffectText(const FIkkiItemDefinition& Item)
{
	switch (Item.Type)
	{
	case EIkkiItemType::Ship: return TEXT("Voir sa fiche au hangar");
	case EIkkiItemType::Material: return TEXT("Mat\u00E9riau de fabrication (atelier)");
	default: break;
	}
	const TArray<FIkkiItemEffect> Effects = GetEffects(Item);
	const FIkkiItemEffect* Main = Effects.FindByPredicate([](const FIkkiItemEffect& Effect) { return Effect.bMain; });
	Main = Main || Effects.IsEmpty() ? Main : &Effects[0];
	return Main ? (Main->Column.IsEmpty() ? Main->Name : Main->Column) + TEXT(" ") + Main->GetValueText() : FString(TEXT("Effet \u00E0 venir"));
}
