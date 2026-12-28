#include "UI/Kit/SIkkiCard.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float CardDimmedBrightness = 0.55f;
	constexpr float CardOwnedBrightness = 0.25f;

	TSharedRef<STextBlock> MakeCardText(const TAttribute<FText>& Text, const FSlateFontInfo& Font, const TAttribute<FSlateColor>& Color)
	{
		return SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(Color);
	}
}

void SIkkiCard::Construct(const FArguments& InArgs)
{
	OnClicked = InArgs._OnClicked;
	IsSelected = InArgs._IsSelected;
	IsDimmed = InArgs._IsDimmed;
	IsOwned = InArgs._IsOwned;

	ChildSlot
	[
		SNew(SBox).HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SButton)
				.ButtonStyle(&SIkkiButton::GetStyle())
				.ButtonColorAndOpacity_Lambda([this]() { return FSlateColor(Shade(IsSelected.Get() ? IkkiUiStyle::CardSelected() : IkkiUiStyle::Card())); })
				.ContentPadding(FMargin(10.f))
				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				.OnClicked(this, &SIkkiCard::HandleClicked)
				[
					MakeContent(InArgs)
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

TSharedRef<SWidget> SIkkiCard::MakeContent(const FArguments& InArgs) const
{
	auto MakeShaded = [this](const FLinearColor& Color)
	{
		return TAttribute<FSlateColor>::CreateLambda([this, Color]() { return FSlateColor(Shade(Color)); });
	};
	const TAttribute<FSlateColor> BottomColor = TAttribute<FSlateColor>::CreateLambda([this]()
	{
		return FSlateColor(IsOwned.Get() ? IkkiUiStyle::Gain() : Shade(IkkiUiStyle::Accent()));
	});
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(nullptr)
			.Padding(0.f)
			.ColorAndOpacity_Lambda([this]() { return Shade(FLinearColor::White); })
			[
				InArgs._Icon.IsValid() ? InArgs._Icon.ToSharedRef() : SNullWidget::NullWidget
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ MakeCardText(InArgs._Name, IkkiUiStyle::BodyFont(), MakeShaded(IkkiUiStyle::Text())) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					MakeCardText(InArgs._Bottom, IkkiUiStyle::SmallFont(), BottomColor)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MakeCardText(InArgs._Corner, IkkiUiStyle::SmallFont(), MakeShaded(IkkiUiStyle::TextDim()))
				]
			]
		];
}

float SIkkiCard::GetBrightness() const
{
	return IsOwned.Get() ? CardOwnedBrightness : IsDimmed.Get() ? CardDimmedBrightness : 1.f;
}

FLinearColor SIkkiCard::Shade(const FLinearColor& Color) const
{
	return Color.CopyWithNewOpacity(Color.A * GetBrightness());
}

FReply SIkkiCard::HandleClicked()
{
	OnClicked.ExecuteIfBound();
	return FReply::Handled();
}
