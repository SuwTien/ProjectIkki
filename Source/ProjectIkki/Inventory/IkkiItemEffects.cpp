#include "Inventory/IkkiItemEffects.h"

#include "Core/IkkiNumberText.h"
#include "Data/IkkiAimSettings.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiMissileSettings.h"

namespace
{
	constexpr float ItemEffectCmToM = 0.01f;
	constexpr float ItemEffectCmPerSecondToKmh = 0.036f;

	/** Communs à toutes les armes pour l'instant : un tir d'une munition, et une cible dans le cercle est toujours touchée. */
	const TCHAR* const ItemEffectShots = TEXT("1 x 1");
	constexpr float ItemEffectHitChance = 100.f;

	/** Début de la fiche d'une arme, le même pour un canon et un missile. */
	TArray<FIkkiItemEffect> MakeWeaponEffects(const TCHAR* DamageName, float Damage)
	{
		FIkkiItemEffect Shots;
		Shots.Name = TEXT("Tirs");
		Shots.Text = ItemEffectShots;
		return { Shots, { DamageName, Damage }, { TEXT("Probabilit\u00E9 de toucher"), ItemEffectHitChance, TEXT("%") } };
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
		const FIkkiCannonSettings Cannon;
		TArray<FIkkiItemEffect> Effects = MakeWeaponEffects(TEXT("D\u00E9g\u00E2ts"), Item.Value);
		Effects.Add({ TEXT("Cadence de tir"), 1.f / Cannon.FireInterval, TEXT("/s") });
		Effects.Add({ TEXT("Port\u00E9e"), Cannon.Range * ItemEffectCmToM, TEXT("m") });
		Effects.Add({ TEXT("Angle de vis\u00E9e"), FIkkiAimSettings().AimHalfAngle, TEXT("\u00B0") });
		return Effects;
	}
	case EIkkiItemType::Missile:
	{
		const FIkkiMissileSettings Missile;
		TArray<FIkkiItemEffect> Effects = MakeWeaponEffects(TEXT("D\u00E9g\u00E2ts par munition"), Item.Value);
		Effects.Add({ TEXT("Temps de recharge"), Missile.Cooldown, TEXT("s"), false, true });
		Effects.Add({ TEXT("Vitesse du missile"), Missile.Speed * ItemEffectCmPerSecondToKmh, TEXT("km/h") });
		Effects.Add({ TEXT("Angle de braquage max"), Missile.TurnRate, TEXT("\u00B0/s") });
		Effects.Add({ TEXT("Port\u00E9e de poursuite"), Missile.Range * ItemEffectCmToM, TEXT("m") });
		Effects.Add({ TEXT("Angle d'acquisition"), FIkkiAimSettings().AimHalfAngle, TEXT("\u00B0") });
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
