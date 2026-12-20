#include "UI/Kit/SIkkiButton.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiButton::Construct(const FArguments& InArgs)
{
	OnClicked = InArgs._OnClicked;

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(IkkiUiStyle::ButtonWidth)
		.HeightOverride(IkkiUiStyle::ButtonHeight)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(IkkiUiStyle::Accent())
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

FReply SIkkiButton::HandleClicked()
{
	OnClicked.ExecuteIfBound();
	return FReply::Handled();
}
