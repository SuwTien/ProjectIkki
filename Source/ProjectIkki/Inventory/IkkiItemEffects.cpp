#include "Inventory/IkkiItemEffects.h"

namespace
{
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
	case EIkkiItemType::Armor:
		Stats.BonusHealth = FMath::Max(0.f, Item.Value);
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

FString IkkiItemEffects::GetEffectText(const FIkkiItemDefinition& Item)
{
	switch (Item.Type)
	{
	case EIkkiItemType::Cannon: return FString::Printf(TEXT("D\u00E9g\u00E2ts par balle %g"), Item.Value);
	case EIkkiItemType::Missile: return FString::Printf(TEXT("D\u00E9g\u00E2ts du missile %g"), Item.Value);
	case EIkkiItemType::Engine: return FString::Printf(TEXT("Vitesse %g %%"), Item.Value);
	case EIkkiItemType::Armor: return FString::Printf(TEXT("Vie +%g"), Item.Value);
	case EIkkiItemType::Electronics:
		return IsRadar(Item) ? FString::Printf(TEXT("Port\u00E9e de verrouillage +%g %%"), Item.Value) : FString(TEXT("Effet \u00E0 venir"));
	case EIkkiItemType::Material: return TEXT("Mat\u00E9riau de fabrication (atelier)");
	default: return FString();
	}
}
