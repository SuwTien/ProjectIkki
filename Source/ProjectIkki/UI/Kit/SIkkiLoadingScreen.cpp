#include "UI/Kit/SIkkiLoadingScreen.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiLoadingScreen::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.02f, 1.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(InArgs._Text)
			.Font(IkkiUiStyle::TitleFont())
			.ColorAndOpacity(IkkiUiStyle::Accent())
		]
	];
}
