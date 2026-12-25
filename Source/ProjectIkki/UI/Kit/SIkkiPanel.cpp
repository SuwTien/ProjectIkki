#include "UI/Kit/SIkkiPanel.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiPanel::Construct(const FArguments& InArgs)
{
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		MakeGlass(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			.Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 2.f)
			[
				SNew(STextBlock)
				.Text(InArgs._Title)
				.Font(IkkiUiStyle::TitleFont())
				.ColorAndOpacity(IkkiUiStyle::Accent())
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			[
				InArgs._Content.Widget
			])
	];
}

TSharedRef<SWidget> SIkkiPanel::MakeGlass(const TSharedRef<SWidget>& Content)
{
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(IkkiUiStyle::PanelBrush())
			.BorderBackgroundColor(IkkiUiStyle::Panel())
			.Padding(IkkiUiStyle::PanelPadding)
			[
				Content
			]
		]
		+ SOverlay::Slot()
		[
			SNew(SImage)
			.Image(IkkiUiStyle::PanelLineBrush())
			.ColorAndOpacity(IkkiUiStyle::Line())
			.Visibility(EVisibility::HitTestInvisible)
		];
}
