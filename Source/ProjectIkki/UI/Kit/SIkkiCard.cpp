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

namespace
{
	TSharedRef<STextBlock> MakeCardText(const TAttribute<FText>& Text, const FSlateFontInfo& Font, const FLinearColor& Color, bool bWrap)
	{
		return SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(Color).AutoWrapText(bWrap);
	}
}

void SIkkiCard::Construct(const FArguments& InArgs)
{
	OnClicked = InArgs._OnClicked;
	IsSelected = InArgs._IsSelected;
	IsDimmed = InArgs._IsDimmed;

	SetColorAndOpacity(TAttribute<FLinearColor>::CreateLambda([this]() { return FLinearColor(1.f, 1.f, 1.f, IsDimmed.Get() ? 0.55f : 1.f); }));

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(InArgs._Row ? FOptionalSize() : FOptionalSize(Width))
		.HeightOverride(InArgs._Row ? RowHeight : Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SButton)
				.ButtonStyle(&SIkkiButton::GetStyle())
				.ButtonColorAndOpacity_Lambda([this]() { return FSlateColor(IsSelected.Get() ? IkkiUiStyle::CardSelected() : IkkiUiStyle::Card()); })
				.ContentPadding(InArgs._Row ? FMargin(10.f) : FMargin(14.f))
				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				.OnClicked(this, &SIkkiCard::HandleClicked)
				[
					InArgs._Row ? MakeRowContent(InArgs) : MakeColumnContent(InArgs)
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

TSharedRef<SWidget> SIkkiCard::MakeColumnContent(const FArguments& InArgs)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				InArgs._Icon.IsValid() ? InArgs._Icon.ToSharedRef() : SNullWidget::NullWidget
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Top)
			[
				MakeCardText(InArgs._Corner, IkkiUiStyle::SmallFont(), IkkiUiStyle::Text(), false)
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[ MakeCardText(InArgs._Name, IkkiUiStyle::ButtonFont(), IkkiUiStyle::Text(), true) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
		[
			MakeCardText(InArgs._Bottom, IkkiUiStyle::BodyFont(), IkkiUiStyle::Accent(), true)
		];
}

TSharedRef<SWidget> SIkkiCard::MakeRowContent(const FArguments& InArgs)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			InArgs._Icon.IsValid() ? InArgs._Icon.ToSharedRef() : SNullWidget::NullWidget
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ MakeCardText(InArgs._Name, IkkiUiStyle::BodyFont(), IkkiUiStyle::Text(), false) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					MakeCardText(InArgs._Bottom, IkkiUiStyle::SmallFont(), IkkiUiStyle::Accent(), false)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeCardText(InArgs._Corner, IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim(), false)
				]
			]
		];
}

FReply SIkkiCard::HandleClicked()
{
	OnClicked.ExecuteIfBound();
	return FReply::Handled();
}
