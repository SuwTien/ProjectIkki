#include "Inventory/IkkiLoadoutComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Mastery/IkkiMasteryEffects.h"
#include "Progression/IkkiProgressionRules.h"
#include "Supply/IkkiSupplyRules.h"
#include "UI/NameTags/IkkiNameTagComponent.h"

// Ce que l'équipement reçu change sur l'avion : fiche, points, pièces, maîtrises.

void UIkkiLoadoutComponent::ApplyLoadout()
{
	const UGameInstance& GameInstance = *GetWorld()->GetGameInstance();
	FIkkiLoadoutStats Stats;
	FName HullId; // Avion nommé par le vaisseau, et sa teinte.
	FLinearColor HullTint = FLinearColor::White;
	// Moteur et armes montés ; sans pièce, les réglages de base restent.
	FIkkiFlightSettings FlightSettings = BaseFlight;
	FIkkiBoostSettings BoostSettings = BaseBoost;
	FIkkiCannonSettings CannonSettings = BaseCannon;
	FIkkiMissileSettings MissileSettings = BaseMissile;
	FIkkiAimSettings AimSettings = BaseAim;
	if (const UIkkiItemCatalog* Catalog = GameInstance.GetSubsystem<UIkkiItemCatalog>())
	{
		Bonuses = IkkiItemBonusMath::SumEquipment(GameInstance, Loadout.Equipped);
		for (const FIkkiItemInstance& Part : Loadout.Equipped)
		{
			if (const FIkkiItemDefinition* Item = Catalog->Find(Part.Id))
			{
				IkkiItemEffects::Apply(*Item, Stats);
				if (Item->Type == EIkkiItemType::Cannon)
				{
					IkkiItemEffects::SetWeapon(*Item, CannonSettings);
				}
				else if (Item->Type == EIkkiItemType::Missile)
				{
					IkkiItemEffects::SetWeapon(*Item, MissileSettings);
				}
				else if (Item->Type == EIkkiItemType::Engine)
				{
					IkkiItemEffects::SetEngine(*Item, FlightSettings, BoostSettings);
				}
				else if (Item->Type == EIkkiItemType::Electronics)
				{
					IkkiItemEffects::SetRadar(*Item, AimSettings);
				}
				else if (Item->Type == EIkkiItemType::Ship)
				{
					HullId = Item->Hull;
					HullTint = Item->Tint;
				}
			}
		}
	}

	// Réserves de munitions de cette classe (Ravitaillement.csv).
	const UIkkiSupplyRules* Supplies = GameInstance.GetSubsystem<UIkkiSupplyRules>();
	auto GetSupplyMax = [this, Supplies](EIkkiSupply Supply) { return Supplies ? Supplies->Get(Supply, GetAircraftClasses()).Maximum : 0; };

	// Fiche de l'avion et bonus des pièces : ils multiplient les vitesses et les maniabilités du moteur.
	const FIkkiShipSheet& Sheet = GetShipSheet();
	const float SpeedFactor = (Sheet.Speed + Bonuses.Aircraft.Get(EIkkiBonusStat::Speed)) / 100.f;
	const float HandlingFactor = (Sheet.Handling + Bonuses.Aircraft.Get(EIkkiBonusStat::Handling)) / 100.f;

	// Réact et précision de l'avion et du pilote s'ajoutent à celles de l'arme.
	const UIkkiProgressionRules* Rules = GameInstance.GetSubsystem<UIkkiProgressionRules>();
	const FIkkiStatDefinition FireRateStat = Rules ? Rules->GetStat(EIkkiStat::FireRate) : FIkkiStatDefinition();
	const float FireRate = GetStatValue(EIkkiStat::FireRate);
	const float Precision = GetStatValue(EIkkiStat::Precision);
	IkkiItemEffects::AddWeaponBonuses(FireRate, FireRateStat, Precision, Bonuses.Cannon, CannonSettings);
	IkkiItemEffects::AddWeaponBonuses(FireRate, FireRateStat, Precision, Bonuses.Missile, MissileSettings);

	// Maîtrises du pilote : elles s'additionnent au reste.
	OwnedSkills.Rebuild(GameInstance, Loadout);
	CannonSettings.AttackBonus += IkkiMasteryEffects::GetWeaponAttack(GameInstance, Loadout, FindEquipped(EIkkiItemType::Cannon));
	MissileSettings.AttackBonus += IkkiMasteryEffects::GetWeaponAttack(GameInstance, Loadout, FindEquipped(EIkkiItemType::Missile));
	IkkiMasteryEffects::Improve(GameInstance, Loadout, BoostSettings);

	AActor* OwningActor = GetOwner();
	if (UIkkiFlightComponent* Flight = OwningActor->FindComponentByClass<UIkkiFlightComponent>())
	{
		// Seulement ce que l'équipement change : les réglages du joueur (souris) restent.
		Flight->Settings.SlowSpeed = FlightSettings.SlowSpeed * SpeedFactor;
		Flight->Settings.NormalSpeed = FlightSettings.NormalSpeed * SpeedFactor;
		Flight->Settings.FastSpeed = FlightSettings.FastSpeed * SpeedFactor;
		Flight->Settings.Acceleration = BaseFlight.Acceleration * 100.f / Sheet.Weight;
		Flight->Settings.SlowTurnRate = FlightSettings.SlowTurnRate * HandlingFactor;
		Flight->Settings.NormalTurnRate = FlightSettings.NormalTurnRate * HandlingFactor;
		Flight->Settings.FastTurnRate = FlightSettings.FastTurnRate * HandlingFactor;
		Flight->Settings.BoostTurnRate = FlightSettings.BoostTurnRate * HandlingFactor;
		Flight->Settings.TurnHeaviness = Sheet.Heaviness / 100.f;
	}
	if (UIkkiBoostComponent* Boost = OwningActor->FindComponentByClass<UIkkiBoostComponent>())
	{
		BoostSettings.BoostSpeed *= SpeedFactor;
		Boost->SetSettings(BoostSettings);
	}
	if (UIkkiRollComponent* Roll = OwningActor->FindComponentByClass<UIkkiRollComponent>())
	{
		Roll->Settings = BaseRoll;
		IkkiMasteryEffects::Improve(GameInstance, Loadout, Roll->Settings);
	}
	if (UIkkiHullComponent* Hull = OwningActor->FindComponentByClass<UIkkiHullComponent>())
	{
		Hull->SetHull(HullId, HullTint);
	}
	if (UIkkiHealthComponent* Health = OwningActor->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->SetMaxHealth(GetStatValue(EIkkiStat::Health));
		Health->SetMaxHullShield(GetStatValue(EIkkiStat::Shield));
	}
	if (UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		Cannon->Settings = CannonSettings;
		Cannon->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Cannon));
	}
	if (UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Launcher->Settings = MissileSettings;
		Launcher->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Missile));
	}
	if (UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		IkkiItemEffects::AddRadarBonus(Bonuses.Aircraft.Get(EIkkiBonusStat::Range), AimSettings);
		AimSettings.AimHalfAngle = CannonSettings.AimHalfAngle; // Le cercle à l'écran est celui du canon.
		Aim->Settings = AimSettings;
	}
	if (UIkkiNameTagComponent* NameTag = OwningActor->FindComponentByClass<UIkkiNameTagComponent>())
	{
		NameTag->SetLevel(Loadout.PilotLevel);
	}
}
