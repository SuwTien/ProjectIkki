#include "UI/Inventory/SIkkiShipSheetView.h"

#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Kit/SIkkiInfoCard.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	constexpr float SheetCoefficientWidth = 90.f;
}

TArray<FIkkiInfoLine> SIkkiShipSheetView::MakeLines(const UGameInstance* GameInstance, FName ShipId)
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
		Lines.Add({ Definition.Name, IkkiNumberText::Make(Sheet.GetBase(Stat)) + TEXT(" ") + Definition.Unit,
			TEXT("x") + IkkiNumberText::Make(Sheet.GetCoefficient(Stat)) });
	}
	Lines.Add({ TEXT("Recharge du Flux"), IkkiNumberText::Make(Sheet.FluxRecharge) + TEXT(" /s") });
	Lines.Add({ TEXT("Vitesse"), IkkiNumberText::Make(Sheet.Speed) + TEXT(" %") });
	Lines.Add({ TEXT("Maniabilit\u00E9"), IkkiNumberText::Make(Sheet.Handling) + TEXT(" %") });
	Lines.Add({ TEXT("Poids"), IkkiNumberText::Make(Sheet.Weight) });
	if (Sheet.Healing != 0.f)
	{
		Lines.Add({ TEXT("Soins"), IkkiNumberText::MakeSigned(Sheet.Healing) + TEXT(" %") });
	}
	return Lines;
}

void SIkkiShipSheetView::Construct(const FArguments& InArgs)
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (const FIkkiInfoLine& Line : MakeLines(InArgs._GameInstance, InArgs._ShipId))
	{
		Rows->AddSlot().AutoHeight().Padding(0.f, 1.f)[ SIkkiInfoCard::MakeLine(Line, IkkiUiStyle::BodyFont(), SheetCoefficientWidth) ];
	}
	ChildSlot[ Rows ];
}
