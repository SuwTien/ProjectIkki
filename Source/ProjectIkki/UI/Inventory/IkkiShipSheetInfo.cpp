#include "UI/Inventory/IkkiShipSheetInfo.h"

#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiBonusStats.h"
#include "Progression/IkkiProgressionRules.h"

TArray<FIkkiInfoLine> IkkiShipSheetInfo::MakeLines(const UGameInstance* GameInstance, FName ShipId, const FIkkiBonusTotals& Bonuses)
{
	TArray<FIkkiInfoLine> Lines;
	const UIkkiShipSheets* Sheets = GameInstance ? GameInstance->GetSubsystem<UIkkiShipSheets>() : nullptr;
	const UIkkiProgressionRules* Rules = GameInstance ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (!Sheets || !Rules)
	{
		return Lines;
	}
	const FIkkiShipSheet& Sheet = Sheets->Get(ShipId);
	Lines.Add({ FString(), TEXT("Avion"), TEXT("Points") });
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		const EIkkiStat Stat = static_cast<EIkkiStat>(Index);
		const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
		Lines.Add({ Definition.Name, IkkiNumberText::WithUnit(IkkiNumberText::Make(Sheet.GetBase(Stat) * Definition.ShownSign), Definition.Unit),
			TEXT("x") + IkkiNumberText::Make(Sheet.GetCoefficient(Stat)) });
		Lines.Last().Bonus = IkkiBonusStats::MakeBonusText(static_cast<EIkkiBonusStat>(Index), Bonuses, *Rules);
	}
	Lines.Add({ TEXT("Recharge du Flux"), IkkiNumberText::Make(Sheet.FluxRecharge) + TEXT(" /s") });
	Lines.Add({ TEXT("Vitesse"), IkkiNumberText::Make(Sheet.Speed) + TEXT(" %") });
	Lines.Last().Bonus = IkkiBonusStats::MakeBonusText(EIkkiBonusStat::Speed, Bonuses, *Rules);
	Lines.Add({ TEXT("Maniabilit\u00E9"), IkkiNumberText::Make(Sheet.Handling) + TEXT(" %") });
	Lines.Last().Bonus = IkkiBonusStats::MakeBonusText(EIkkiBonusStat::Handling, Bonuses, *Rules);
	Lines.Add({ TEXT("Poids"), IkkiNumberText::Make(Sheet.Weight) });
	if (Sheet.Healing != 0.f)
	{
		Lines.Add({ TEXT("Soins"), IkkiNumberText::MakeSigned(Sheet.Healing) + TEXT(" %") });
	}
	return Lines;
}
