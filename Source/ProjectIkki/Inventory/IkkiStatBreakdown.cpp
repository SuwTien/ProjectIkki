#include "Inventory/IkkiStatBreakdown.h"

#include "Data/IkkiAimSettings.h"
#include "Data/IkkiBoostSettings.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiFlightSettings.h"
#include "Data/IkkiMissileSettings.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	constexpr float BreakdownCmPerSecondToKmh = 0.036f;
	constexpr float BreakdownCmToM = 0.01f;

	/** Vitesse ou maniabilité : celle du moteur, plus ou moins ce que la fiche de l'avion (en %) y change, plus le bonus des pièces (en %). */
	FIkkiStatLine MakeEngineLine(const TCHAR* Name, const TCHAR* Unit, float EngineValue, float ShipPercent, float BonusPercent)
	{
		return { Name, Unit, EngineValue * (ShipPercent - 100.f) / 100.f, 0.f, EngineValue * (100.f + BonusPercent) / 100.f };
	}

	/** Dégâts d'une arme : ceux de la pièce (ou de l'avion sans pièce), plus ce que l'attaque de l'avion, du pilote, des pièces et de l'arme elle-même (en %) y ajoute. */
	FIkkiStatLine MakeDamageLine(const TCHAR* Name, float PartDamage, float DefaultDamage, const FIkkiStatLine& Attack, float WeaponAttack)
	{
		const bool bHasPart = PartDamage >= 0.f;
		const float Damage = bHasPart ? PartDamage : DefaultDamage;
		FIkkiStatLine Line;
		Line.Name = Name;
		Line.Ship = Damage * Attack.Ship / 100.f + (bHasPart ? 0.f : Damage);
		Line.Pilot = Damage * Attack.Pilot / 100.f;
		Line.Parts = Damage * (Attack.Parts + WeaponAttack) / 100.f + (bHasPart ? Damage : 0.f);
		return Line;
	}
}

TArray<FIkkiStatLine> IkkiStatBreakdown::Make(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped)
{
	TArray<FIkkiStatLine> Lines;
	const UIkkiItemCatalog* Catalog = GameInstance.GetSubsystem<UIkkiItemCatalog>();
	const UIkkiShipSheets* Sheets = GameInstance.GetSubsystem<UIkkiShipSheets>();
	const UIkkiProgression* Progression = GameInstance.GetSubsystem<UIkkiProgression>();
	const UIkkiProgressionRules* Rules = GameInstance.GetSubsystem<UIkkiProgressionRules>();
	constexpr int32 ShipSlot = static_cast<int32>(EIkkiItemType::Ship);
	if (!Catalog || !Sheets || !Progression || !Rules || !Equipped.IsValidIndex(ShipSlot))
	{
		return Lines;
	}

	const FName ShipId = Equipped[ShipSlot].Id;
	const FIkkiShipSheet& Sheet = Sheets->Get(ShipId);
	FIkkiLoadoutStats PartStats;
	for (const FIkkiItemInstance& Part : Equipped)
	{
		if (const FIkkiItemDefinition* Item = Catalog->Find(Part.Id))
		{
			IkkiItemEffects::Apply(*Item, PartStats);
		}
	}

	const FIkkiEquipmentBonuses Bonuses = IkkiItemBonusMath::SumEquipment(GameInstance, Equipped);

	// Les huit stats à points.
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		const EIkkiStat Stat = static_cast<EIkkiStat>(Index);
		const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
		Lines.Add({ Definition.Name, Definition.Unit, Sheet.GetBase(Stat), Sheets->GetPointsBonus(ShipId, Stat, Progression->GetStatPoints(Stat)), Bonuses.Aircraft.Get(Stat), Definition.ShownSign });
	}
	const FIkkiStatLine Attack = Lines[static_cast<int32>(EIkkiStat::Attack)];

	// Même calcul que dans UIkkiLoadoutComponent::ApplyLoadout.
	constexpr int32 EngineSlot = static_cast<int32>(EIkkiItemType::Engine);
	const FIkkiItemDefinition* Engine = Equipped.IsValidIndex(EngineSlot) ? Catalog->Find(Equipped[EngineSlot].Id) : nullptr;
	FIkkiFlightSettings Flight;
	FIkkiBoostSettings Boost;
	if (Engine)
	{
		IkkiItemEffects::SetEngine(*Engine, Flight, Boost);
	}
	const float SpeedBonus = Bonuses.Aircraft.Get(EIkkiBonusStat::Speed);
	Lines.Add(MakeEngineLine(TEXT("Vitesse normale"), TEXT("km/h"), Flight.NormalSpeed * BreakdownCmPerSecondToKmh, Sheet.Speed, SpeedBonus));
	Lines.Add(MakeEngineLine(TEXT("Vitesse haute"), TEXT("km/h"), Flight.FastSpeed * BreakdownCmPerSecondToKmh, Sheet.Speed, SpeedBonus));
	Lines.Add(MakeEngineLine(TEXT("Maniabilit\u00E9"), TEXT("\u00B0/s"), Flight.NormalTurnRate, Sheet.Handling, Bonuses.Aircraft.Get(EIkkiBonusStat::Handling)));
	Lines.Add(MakeDamageLine(TEXT("D\u00E9g\u00E2ts canon"), PartStats.CannonDamage, FIkkiCannonSettings().Damage, Attack, Bonuses.Cannon.Get(EIkkiBonusStat::Attack)));
	Lines.Add(MakeDamageLine(TEXT("D\u00E9g\u00E2ts missile"), PartStats.MissileDamage, FIkkiMissileSettings().Damage, Attack, Bonuses.Missile.Get(EIkkiBonusStat::Attack)));

	// Portées du radar, tout vient de la pièce (sans pièce : celles de l'avion nu).
	constexpr int32 RadarSlot = static_cast<int32>(EIkkiItemType::Electronics);
	FIkkiAimSettings Radar;
	if (const FIkkiItemDefinition* RadarItem = Equipped.IsValidIndex(RadarSlot) ? Catalog->Find(Equipped[RadarSlot].Id) : nullptr)
	{
		IkkiItemEffects::SetRadar(*RadarItem, Radar);
	}
	IkkiItemEffects::AddRadarBonus(Bonuses.Aircraft.Get(EIkkiBonusStat::Range), Radar);
	Lines.Add({ TEXT("Radar, canon"), TEXT("m"), 0.f, 0.f, Radar.CannonRange * BreakdownCmToM });
	Lines.Add({ TEXT("Radar, missiles"), TEXT("m"), 0.f, 0.f, Radar.MissileRange * BreakdownCmToM });
	return Lines;
}
