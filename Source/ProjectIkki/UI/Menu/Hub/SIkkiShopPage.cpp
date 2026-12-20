#include "UI/Menu/Hub/SIkkiShopPage.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiShopPage::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(InArgs._ShopName)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Boutique bient\u00F4t ouverte.")))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Retour au hangar"))).OnClicked(InArgs._OnBack)
			]
		]
	];
}
