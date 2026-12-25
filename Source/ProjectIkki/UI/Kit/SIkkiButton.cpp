#include "UI/Kit/SIkkiButton.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

const FButtonStyle& SIkkiButton::GetStyle()
{
	static const FButtonStyle Style = []()
	{
		// La teinte se multiplie avec la couleur du bouton : 1 sous la souris, un peu moins au repos.
		auto MakeState = [](float Shade)
		{
			FSlateBrush Brush = *IkkiUiStyle::ButtonBrush();
			Brush.TintColor = FSlateColor(FLinearColor(Shade, Shade, Shade, 1.f));
			return Brush;
		};
		return FButtonStyle()
			.SetNormal(MakeState(0.75f))
			.SetHovered(MakeState(1.f))
			.SetPressed(MakeState(0.55f))
			.SetDisabled(MakeState(0.3f))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
	}();
	return Style;
}

void SIkkiButton::Construct(const FArguments& InArgs)
{
	OnClicked = InArgs._OnClicked;
	IsSelected = InArgs._IsSelected;
	bPrimary = InArgs._Primary;
	bInGroup = InArgs._IsSelected.IsBound();

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(InArgs._Width > 0.f ? InArgs._Width : IkkiUiStyle::ButtonWidth)
		.HeightOverride(IkkiUiStyle::ButtonHeight)
		[
			SNew(SButton)
			.ButtonStyle(&GetStyle())
			.ButtonColorAndOpacity(this, &SIkkiButton::GetColor)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked(this, &SIkkiButton::HandleClicked)
			[
				SNew(STextBlock)
				.Text(InArgs._Text)
				.Font(IkkiUiStyle::ButtonFont())
				.ColorAndOpacity(bPrimary ? IkkiUiStyle::ActionText() : IkkiUiStyle::Text())
			]
		]
	];
}

FSlateColor SIkkiButton::GetColor() const
{
	if (bPrimary)
	{
		return FSlateColor(IkkiUiStyle::Action());
	}
	const bool bDimmed = bInGroup && !IsSelected.Get();
	return FSlateColor(bDimmed ? IkkiUiStyle::Card() : IkkiUiStyle::CardSelected());
}

FReply SIkkiButton::HandleClicked()
{
	OnClicked.ExecuteIfBound();
	return FReply::Handled();
}
