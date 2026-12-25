#include "UI/Kit/SIkkiCard.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiCard::Construct(const FArguments& InArgs)
{
	OnClicked = InArgs._OnClicked;
	IsSelected = InArgs._IsSelected;
	IsDimmed = InArgs._IsDimmed;

	SetColorAndOpacity(TAttribute<FLinearColor>::CreateLambda([this]() { return FLinearColor(1.f, 1.f, 1.f, IsDimmed.Get() ? 0.55f : 1.f); }));

	ChildSlot
	[
		SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SButton)
				.ButtonStyle(&SIkkiButton::GetStyle())
				.ButtonColorAndOpacity_Lambda([this]() { return FSlateColor(IsSelected.Get() ? IkkiUiStyle::CardSelected() : IkkiUiStyle::Card()); })
				.ContentPadding(FMargin(14.f))
				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				.OnClicked(this, &SIkkiCard::HandleClicked)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
						[
							InArgs._Icon.IsValid() ? InArgs._Icon.ToSharedRef() : SNullWidget::NullWidget
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Top)
						[
							SNew(STextBlock).Text(InArgs._Corner).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::Text())
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(InArgs._Name).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text()).AutoWrapText(true)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
					[
						SNew(STextBlock).Text(InArgs._Bottom).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Accent()).AutoWrapText(true)
					]
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SImage)
				.Image(IkkiUiStyle::ButtonLineBrush())
				.ColorAndOpacity(IkkiUiStyle::Accent())
				.Visibility_Lambda([this]() { return IsSelected.Get() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
		]
	];
}

FReply SIkkiCard::HandleClicked()
{
	OnClicked.ExecuteIfBound();
	return FReply::Handled();
}
