#include "UI/Kit/SIkkiButton.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiButton::Construct(const FArguments& InArgs)
{
	OnClicked = InArgs._OnClicked;
	IsSelected = InArgs._IsSelected;
	bInGroup = InArgs._IsSelected.IsBound();

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(InArgs._Width > 0.f ? InArgs._Width : IkkiUiStyle::ButtonWidth)
		.HeightOverride(IkkiUiStyle::ButtonHeight)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(this, &SIkkiButton::GetColor)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked(this, &SIkkiButton::HandleClicked)
			[
				SNew(STextBlock)
				.Text(InArgs._Text)
				.Font(IkkiUiStyle::ButtonFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
			]
		]
	];
}

FSlateColor SIkkiButton::GetColor() const
{
	const bool bDimmed = bInGroup && !IsSelected.Get();
	return FSlateColor(bDimmed ? IkkiUiStyle::Accent() * FLinearColor(0.45f, 0.45f, 0.45f, 1.f) : IkkiUiStyle::Accent());
}

FReply SIkkiButton::HandleClicked()
{
	OnClicked.ExecuteIfBound();
	return FReply::Handled();
}
