#include "UI/Inventory/SIkkiPartCard.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiPartCard::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	Type = InArgs._Type;
	IsHighlighted = InArgs._IsHighlighted;

	ChildSlot
	[
		SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(IkkiUiStyle::ButtonBrush())
				.BorderBackgroundColor_Lambda([this]() { return FSlateColor(IsHighlighted.Get() ? IkkiUiStyle::CardSelected() : IkkiUiStyle::Card()); })
				.Padding(IkkiUiStyle::Spacing)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
						[
							SNew(SIkkiItemSlot).Inventory(InArgs._Inventory).SlotRef(GetSlotRef()).CanEquip(InArgs._CanEquip)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock).Text(FText::FromString(UIkkiItemCatalog::GetTypeName(Type))).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text()).AutoWrapText(true)
								.Text(this, &SIkkiPartCard::GetPartName)
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
					[
						SNew(STextBlock).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::Gain()).AutoWrapText(true)
						.Text_Lambda([this]() { const FIkkiItemDefinition* Part = GetPart(); return Part ? FText::FromString(IkkiItemEffects::GetEffectText(*Part)) : FText::GetEmpty(); })
					]
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SImage)
				.Image(IkkiUiStyle::ButtonLineBrush())
				.ColorAndOpacity_Lambda([this]() { return FSlateColor(IkkiUiStyle::Line().CopyWithNewOpacity(IsHighlighted.Get() ? 1.f : 0.35f)); })
				.Visibility(EVisibility::HitTestInvisible)
			]
		]
	];
}

const FIkkiItemDefinition* SIkkiPartCard::GetPart() const
{
	return Inventory.IsValid() ? Inventory->GetItem(GetSlotRef()) : nullptr;
}

FText SIkkiPartCard::GetPartName() const
{
	const FIkkiItemDefinition* Part = GetPart();
	return FText::FromString(Part ? IkkiItemBonusMath::MakeName(Inventory->GetGameInstance(), *Part, Inventory->GetInstance(GetSlotRef()).Bonuses) : FString(TEXT("Vide")));
}
