#include "UI/Kit/SIkkiConfirm.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiConfirm::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(InArgs._Title)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 2.f)
			[
				SNew(STextBlock)
				.Text(InArgs._Message)
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
				.Justification(ETextJustify::Center)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
				[
					SNew(SIkkiButton).Text(InArgs._ConfirmText).OnClicked(InArgs._OnConfirm)
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
				[
					SNew(SIkkiButton).Text(FText::FromString(TEXT("Annuler"))).OnClicked(InArgs._OnCancel)
				]
			]
		]
	];
}
