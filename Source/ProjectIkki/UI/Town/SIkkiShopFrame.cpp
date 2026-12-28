#include "UI/Town/SIkkiShopFrame.h"

#include "Data/IkkiTownShop.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float ShopCloseWidth = 160.f;

	TSharedRef<STextBlock> MakeFrameText(const TAttribute<FText>& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(Text).Font(Font).ColorAndOpacity(Color);
	}
}

void SIkkiShopFrame::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	const FString Name = InArgs._Shop ? InArgs._Shop->Name.ToUpper() : FString();
	const FString Phrase = InArgs._Shop ? InArgs._Shop->Phrase : FString();

	ChildSlot
	.HAlign(InArgs._Centered ? HAlign_Center : HAlign_Right)
	.VAlign(VAlign_Center)
	.Padding(IkkiUiStyle::PanelPadding)
	[
		// Contenu large : rétréci si l'écran est plus étroit que lui.
		SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
		[
			SIkkiPanel::MakeGlass(
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 2.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ MakeFrameText(FText::FromString(Name), IkkiUiStyle::TitleFont(), IkkiUiStyle::Text()) ]
						+ SVerticalBox::Slot().AutoHeight()[ MakeFrameText(FText::FromString(Phrase), IkkiUiStyle::BodyFont(), IkkiUiStyle::TextDim()) ]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::PanelPadding, 0.f, 0.f, 0.f)
					[
						MakeFrameText(TAttribute<FText>(this, &SIkkiShopFrame::GetCreditsText), IkkiUiStyle::HeadingFont(), IkkiUiStyle::Accent())
					]
				]
				+ SVerticalBox::Slot().AutoHeight()[ InArgs._Content.Widget ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						MakeFrameText(InArgs._Status, IkkiUiStyle::BodyFont(), IkkiUiStyle::Text())
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SIkkiButton).Text(FText::FromString(TEXT("Fermer"))).Width(ShopCloseWidth).OnClicked(InArgs._OnClose)
					]
				])
		]
	];
}

FText SIkkiShopFrame::GetCreditsText() const
{
	return Inventory.IsValid() ? FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Inventory->GetCredits())) : FText::GetEmpty();
}
