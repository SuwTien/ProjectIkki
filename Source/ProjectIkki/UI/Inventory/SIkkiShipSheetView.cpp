#include "UI/Inventory/SIkkiShipSheetView.h"

#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float SheetValueWidth = 90.f;
	constexpr float SheetCoefficientWidth = 80.f;

	TSharedRef<SWidget> MakeSheetText(const FString& Text, bool bDim)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Text))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(bDim ? IkkiUiStyle::TextDim() : IkkiUiStyle::Text());
	}
}

void SIkkiShipSheetView::Construct(const FArguments& InArgs)
{
	const UIkkiShipSheets* Sheets = InArgs._GameInstance ? InArgs._GameInstance->GetSubsystem<UIkkiShipSheets>() : nullptr;
	const UIkkiProgressionRules* Rules = InArgs._GameInstance ? InArgs._GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	if (!Sheets || !Rules)
	{
		return;
	}
	const FIkkiShipSheet& Sheet = Sheets->Get(InArgs._ShipId);
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	AddRow(*Rows, FString(), TEXT("Avion"), TEXT("Tes points"), true);
	for (int32 Index = 0; Index < IkkiStatCount; ++Index)
	{
		const EIkkiStat Stat = static_cast<EIkkiStat>(Index);
		const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
		AddRow(*Rows, Definition.Name, IkkiNumberText::Make(Sheet.GetBase(Stat)) + TEXT(" ") + Definition.Unit,
			TEXT("x") + IkkiNumberText::Make(Sheet.GetCoefficient(Stat)));
	}
	AddRow(*Rows, TEXT("Recharge du Flux"), IkkiNumberText::Make(Sheet.FluxRecharge) + TEXT(" /s"), FString());
	AddRow(*Rows, TEXT("Vitesse"), IkkiNumberText::Make(Sheet.Speed) + TEXT(" %"), FString());
	AddRow(*Rows, TEXT("Maniabilit\u00E9"), IkkiNumberText::Make(Sheet.Handling) + TEXT(" %"), FString());
	AddRow(*Rows, TEXT("Poids"), IkkiNumberText::Make(Sheet.Weight), FString());
	if (Sheet.Healing != 0.f)
	{
		AddRow(*Rows, TEXT("Soins"), IkkiNumberText::MakeSigned(Sheet.Healing) + TEXT(" %"), FString());
	}
	ChildSlot[ Rows ];
}

void SIkkiShipSheetView::AddRow(SVerticalBox& Rows, const FString& Name, const FString& Value, const FString& Coefficient, bool bDim)
{
	Rows.AddSlot().AutoHeight().Padding(0.f, 1.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[ MakeSheetText(Name, true) ]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(SheetValueWidth).HAlign(HAlign_Right)[ MakeSheetText(Value, bDim) ]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(SheetCoefficientWidth).HAlign(HAlign_Right)[ MakeSheetText(Coefficient, bDim) ]
		]
	];
}
