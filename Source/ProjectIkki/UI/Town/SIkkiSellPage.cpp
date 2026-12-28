#include "UI/Town/SIkkiSellPage.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/SIkkiInventoryWindow.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiSellPage::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	Catalog = InArgs._Catalog;

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)
			[
				SNew(SIkkiInventoryWindow).Inventory(InArgs._Inventory)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				SNew(SIkkiPanel)
				.Title(FText::FromString(TEXT("OBJETS VENDUS")))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).WidthOverride(420.f).MaxDesiredHeight(420.f)
						[
							SNew(SScrollBox) + SScrollBox::Slot()[ MakeSoldList() ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
					[
						SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(LastResult); })
						.Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
					]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f)
		[
			SNew(SIkkiButton).Text(FText::FromString(TEXT("Fermer"))).OnClicked(InArgs._OnClose)
		]
	];
}

TSharedRef<SWidget> SIkkiSellPage::MakeSoldList()
{
	// Autant de lignes que d'objets gardés ; une ligne vide est cachée.
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 Index = 0; Index < UIkkiInventory::MaxSoldItems; ++Index)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SHorizontalBox)
			.Visibility(this, &SIkkiSellPage::GetSoldVisibility, Index)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(this, &SIkkiSellPage::GetSoldText, Index).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("R\u00E9cup\u00E9rer"))).Width(140.f)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiSellPage::BuyBack, Index))
			]
		];
	}
	return List;
}

EVisibility SIkkiSellPage::GetSoldVisibility(int32 SoldIndex) const
{
	return Inventory.IsValid() && Inventory->GetSoldItems().IsValidIndex(SoldIndex) ? EVisibility::Visible : EVisibility::Collapsed;
}

FText SIkkiSellPage::GetSoldText(int32 SoldIndex) const
{
	if (!Inventory.IsValid() || !Inventory->GetSoldItems().IsValidIndex(SoldIndex))
	{
		return FText::GetEmpty();
	}
	const UIkkiInventory::FSoldItem& Sold = Inventory->GetSoldItems()[SoldIndex];
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(Sold.Item.Id) : nullptr;
	const FString Name = Item ? IkkiItemBonusMath::MakeName(Inventory->GetGameInstance(), *Item, Sold.Item.Bonuses) : Sold.Item.Id.ToString();
	return FText::FromString(FString::Printf(TEXT("%s - %d cr\u00E9dits"), *Name, Sold.Price));
}

void SIkkiSellPage::BuyBack(int32 SoldIndex)
{
	if (!Inventory.IsValid())
	{
		return;
	}
	switch (Inventory->BuyBack(SoldIndex))
	{
	case UIkkiInventory::EBuyResult::Bought:
		LastResult = TEXT("R\u00E9cup\u00E9r\u00E9, rang\u00E9 dans le sac.");
		break;
	case UIkkiInventory::EBuyResult::NotEnoughCredits:
		LastResult = TEXT("Pas assez de cr\u00E9dits.");
		break;
	case UIkkiInventory::EBuyResult::BagFull:
		LastResult = TEXT("Le sac est plein.");
		break;
	default:
		break; // Les vaisseaux ne se vendent pas.
	}
}
