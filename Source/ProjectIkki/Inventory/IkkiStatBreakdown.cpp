#include "Inventory/IkkiStatBreakdown.h"

#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiMissileSettings.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	const TCHAR* const BreakdownPercent = TEXT("%");

	/** Dégâts d'une arme : ceux de la pièce (ou de l'avion sans pièce), plus ce que l'attaque de l'avion et du pilote y ajoute. */
	FIkkiStatLine MakeDamageLine(const TCHAR* Name, float PartDamage, float DefaultDamage, const FIkkiStatLine& Attack)
	{
		const bool bHasPart = PartDamage >= 0.f;
		const float Damage = bHasPart ? PartDamage : DefaultDamage;
		FIkkiStatLine Line;
		Line.Name = Name;
		Line.Ship = Damage * Attack.Ship / 100.f + (bHasPart ? 0.f : Damage);
		Line.Pilot = Damage * Attack.Pilot / 100.f;
		Line.Parts = bHasPart ? Damage : 0.f;
		return Line;
	}
}

TArray<FIkkiStatLine> IkkiStatBreakdown::Make(const UGameInstance& GameInstance, const TArray<FName>& Equipped)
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

	const FName ShipId = Equipped[ShipSlot];
	const FIkkiShipSheet& Sheet = Sheets->Get(ShipId);
	FIkkiLoadoutStats PartStats;
	for (const FName Id : Equipped)
	{
		if (const FIkkiItemDefinition* Item = Catalog->Find(Id))
		{
			IkkiItemEffects::Apply(*Item, PartStats);
		}
	}

	// Les huit stats à points. Aucune pièce n'y touche encore (préfixes, suffixes et enchantements à venir).
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		const EIkkiStat Stat = static_cast<EIkkiStat>(Index);
		const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
		Lines.Add({ Definition.Name, Definition.Unit, Sheet.GetBase(Stat), Sheets->GetPointsBonus(ShipId, Stat, Progression->GetStatPoints(Stat)), 0.f });
	}
	const FIkkiStatLine Attack = Lines[static_cast<int32>(EIkkiStat::Attack)];

	// Même addition que dans UIkkiLoadoutComponent::ApplyLoadout.
	Lines.Add({ TEXT("Vitesse"), BreakdownPercent, Sheet.Speed, 0.f, (PartStats.SpeedFactor - 1.f) * 100.f });
	Lines.Add({ TEXT("Maniabilit\u00E9"), BreakdownPercent, Sheet.Handling, 0.f, 0.f });
	Lines.Add(MakeDamageLine(TEXT("D\u00E9g\u00E2ts canon"), PartStats.CannonDamage, FIkkiCannonSettings().Damage, Attack));
	Lines.Add(MakeDamageLine(TEXT("D\u00E9g\u00E2ts missile"), PartStats.MissileDamage, FIkkiMissileSettings().Damage, Attack));
	Lines.Add({ TEXT("Port\u00E9e de vis\u00E9e"), BreakdownPercent, 100.f, 0.f, (PartStats.RangeFactor - 1.f) * 100.f });
	return Lines;
}
