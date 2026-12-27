#include "Inventory/IkkiItemEffects.h"

#include "Core/IkkiNumberText.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiMissileSettings.h"

namespace
{
	constexpr float ItemEffectMToCm = 100.f;
	constexpr float ItemEffectKmhToCmPerSecond = 100000.f / 3600.f;

	/** Début de la fiche d'une arme, le même pour un canon et un missile. */
	TArray<FIkkiItemEffect> MakeWeaponEffects(const TCHAR* DamageName, const FIkkiItemDefinition& Item)
	{
		FIkkiItemEffect Shots;
		Shots.Name = TEXT("Tirs");
		Shots.Text = FString::Printf(TEXT("%d x %d"), Item.Weapon.Shots, Item.Weapon.Rounds);
		return { Shots, { DamageName, Item.Value }, { TEXT("Probabilit\u00E9 de toucher"), Item.Weapon.HitChance, TEXT("%") } };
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

	/** Électronique qui allonge la portée de verrouillage : le radar du chasseur. */
	bool IsRadar(const FIkkiItemDefinition& Item)
	{
		return Item.Type == EIkkiItemType::Electronics && Item.AircraftClasses == TEXT("C");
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
	case EIkkiItemType::Engine:
		Stats.SpeedFactor = FMath::Max(0.2f, Item.Value / 100.f);
		break;
	case EIkkiItemType::Electronics:
		if (IsRadar(Item))
		{
			Stats.RangeFactor = 1.f + FMath::Max(0.f, Item.Value) / 100.f;
		}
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
}

FString FIkkiItemEffect::GetValueText() const
{
	if (!Text.IsEmpty())
	{
		return Text;
	}
	const FString Number = bBonus ? IkkiNumberText::MakeSigned(Value) : IkkiNumberText::Make(Value);
	return Unit.IsEmpty() ? Number : Number + TEXT(" ") + Unit;
}

TArray<FIkkiItemEffect> IkkiItemEffects::GetEffects(const FIkkiItemDefinition& Item)
{
	switch (Item.Type)
	{
	case EIkkiItemType::Cannon:
	{
		TArray<FIkkiItemEffect> Effects = MakeWeaponEffects(TEXT("D\u00E9g\u00E2ts"), Item);
		Effects.Add({ TEXT("Cadence de tir"), Item.Weapon.FireRate, TEXT("/s") });
		Effects.Add({ TEXT("Port\u00E9e"), Item.Weapon.Range, TEXT("m") });
		Effects.Add({ TEXT("Angle de vis\u00E9e"), Item.Weapon.Angle, TEXT("\u00B0") });
		return Effects;
	}
	case EIkkiItemType::Missile:
	{
		TArray<FIkkiItemEffect> Effects = MakeWeaponEffects(TEXT("D\u00E9g\u00E2ts par munition"), Item);
		Effects.Add({ TEXT("Temps de recharge"), Item.Weapon.Reload, TEXT("s"), false, true });
		Effects.Add({ TEXT("Vitesse du missile"), Item.Weapon.Speed, TEXT("km/h") });
		Effects.Add({ TEXT("Angle de braquage max"), Item.Weapon.TurnRate, TEXT("\u00B0/s") });
		Effects.Add({ TEXT("Port\u00E9e de poursuite"), Item.Weapon.Range, TEXT("m") });
		Effects.Add({ TEXT("Angle d'acquisition"), Item.Weapon.Angle, TEXT("\u00B0") });
		return Effects;
	}
	case EIkkiItemType::Engine: return { { TEXT("Vitesse"), Item.Value, TEXT("%") } };
	case EIkkiItemType::Electronics:
		return IsRadar(Item) ? TArray<FIkkiItemEffect>{ { TEXT("Port\u00E9e de verrouillage"), Item.Value, TEXT("%"), true } } : TArray<FIkkiItemEffect>();
	default: return {};
	}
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
	const FIkkiItemEffect* Main = Effects.FindByPredicate([](const FIkkiItemEffect& Effect) { return Effect.Text.IsEmpty(); });
	return Main ? Main->Name + TEXT(" ") + Main->GetValueText() : FString(TEXT("Effet \u00E0 venir"));
}
