#include "Inventory/IkkiStatBreakdown.h"

#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiSkillComponent.h"

TArray<FIkkiStatLine> IkkiStatBreakdown::Make(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped)
{
	TArray<FIkkiStatLine> Lines;
	const UIkkiShipSheets* Sheets = GameInstance.GetSubsystem<UIkkiShipSheets>();
	const UIkkiProgression* Progression = GameInstance.GetSubsystem<UIkkiProgression>();
	const UIkkiProgressionRules* Rules = GameInstance.GetSubsystem<UIkkiProgressionRules>();
	constexpr int32 ShipSlot = static_cast<int32>(EIkkiItemType::Ship);
	if (!Sheets || !Progression || !Rules || !Equipped.IsValidIndex(ShipSlot))
	{
		return Lines;
	}

	const FName ShipId = Equipped[ShipSlot].Id;
	const FIkkiShipSheet& Sheet = Sheets->Get(ShipId);
	const FIkkiEquipmentBonuses Bonuses = IkkiItemBonusMath::SumEquipment(GameInstance, Equipped);

	const TArray<FIkkiActiveBuff> Buffs = UIkkiSkillComponent::GetLocalRunningBuffs(GameInstance);

	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		const EIkkiStat Stat = static_cast<EIkkiStat>(Index);
		const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
		FIkkiStatLine& Line = Lines.AddDefaulted_GetRef();
		Line.Name = Definition.Name;
		Line.Unit = Definition.Unit;
		Line.Ship = Sheet.GetBase(Stat);
		Line.Pilot = Sheets->GetPointsBonus(ShipId, Stat, Progression->GetStatPoints(Stat));
		Line.Parts = Bonuses.Aircraft.Get(Stat);
		for (const FIkkiActiveBuff& Buff : Buffs)
		{
			Line.Buffs += UIkkiSkillComponent::GetBuffBonus(static_cast<EIkkiSkillEffect>(Buff.Effect), Buff.Power, Buff.Precision, Stat);
		}
		Line.Maximum = Definition.Maximum;
		Line.ShownSign = Definition.ShownSign;
	}
	return Lines;
}
