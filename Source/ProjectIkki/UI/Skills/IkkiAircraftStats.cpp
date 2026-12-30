#include "UI/Skills/IkkiAircraftStats.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Progression/IkkiBonusStats.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** cm/s -> km/h. */
	constexpr float StatsCmPerSecToKmh = 0.036f;
}

FString IkkiAircraftStats::Describe(const APawn* Pawn, const FString& Classes)
{
	TArray<FString> Lines;
	Lines.Add(FString::Printf(TEXT("AVION : %s"), *IkkiAircraftClass::GetShipName(Classes).ToUpper()));
	Lines.Add(FString());
	if (!Pawn)
	{
		return FString::Join(Lines, TEXT("\n"));
	}

	const FIkkiBuffStats Buffs = UIkkiSkillComponent::GetBuffStats(Pawn);
	if (const UIkkiHealthComponent* Health = Pawn->FindComponentByClass<UIkkiHealthComponent>())
	{
		Lines.Add(FString::Printf(TEXT("Vie : %d / %d"), FMath::CeilToInt(Health->GetHealth()), FMath::RoundToInt(Health->MaxHealth)));
		Lines.Add(FString::Printf(TEXT("Bouclier : %d"), FMath::CeilToInt(Health->GetShield())));
	}
	if (const UIkkiFluxComponent* FluxGauge = Pawn->FindComponentByClass<UIkkiFluxComponent>())
	{
		Lines.Add(FString::Printf(TEXT("Flux : %d / %d"), FMath::FloorToInt(FluxGauge->GetFlux()), FMath::RoundToInt(FluxGauge->GetMaxFlux())));
	}
	if (const UIkkiFlightComponent* Flight = Pawn->FindComponentByClass<UIkkiFlightComponent>())
	{
		Lines.Add(FString::Printf(TEXT("Vitesse : %d km/h (rapide %d)"),
			FMath::RoundToInt(Flight->Settings.NormalSpeed * StatsCmPerSecToKmh), FMath::RoundToInt(Flight->Settings.FastSpeed * StatsCmPerSecToKmh)));
	}
	if (const UIkkiCannonComponent* Cannon = Pawn->FindComponentByClass<UIkkiCannonComponent>())
	{
		Lines.Add(FString::Printf(TEXT("D\u00E9g\u00E2ts canon : %d par balle"), FMath::RoundToInt(Buffs.GetDamage(Cannon->Settings.Damage, Cannon->Settings.AttackBonus))));
	}
	if (const UIkkiMissileLauncherComponent* Launcher = Pawn->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Lines.Add(FString::Printf(TEXT("D\u00E9g\u00E2ts missile : %d (%d salve(s) par tir)"), FMath::RoundToInt(Buffs.GetDamage(Launcher->Settings.Damage, Launcher->Settings.AttackBonus + Buffs.MissileAttack)), Buffs.MissilesPerShot));
	}
	const UIkkiLoadoutComponent* Loadout = Pawn->FindComponentByClass<UIkkiLoadoutComponent>();
	const UIkkiProgressionRules* Rules = Pawn->GetGameInstance() ? Pawn->GetGameInstance()->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (Loadout && Rules)
	{
		Lines.Add(IkkiBonusStats::GetName(EIkkiBonusStat::FireRate, *Rules) + TEXT(" : ")
			+ IkkiBonusStats::MakeValueText(EIkkiBonusStat::FireRate, Loadout->GetStatValue(EIkkiStat::FireRate), *Rules));
	}
	if (const UIkkiAimComponent* Aim = Pawn->FindComponentByClass<UIkkiAimComponent>())
	{
		Lines.Add(FString::Printf(TEXT("Port\u00E9e du radar : canon %d m, missiles %d m"), FMath::RoundToInt(Aim->Settings.CannonRange / 100.f), FMath::RoundToInt(Aim->Settings.MissileRange / 100.f)));
	}
	Lines.Add(FString::Printf(TEXT("D\u00E9fense : %d %%"), FMath::RoundToInt((1.f - Buffs.DamageTakenFactor) * 100.f)));
	Lines.Add(FString::Printf(TEXT("\u00C9vasion : %d %%"), FMath::RoundToInt(Buffs.EvasionChance * 100.f)));
	return FString::Join(Lines, TEXT("\n"));
}
