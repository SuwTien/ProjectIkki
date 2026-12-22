#include "UI/Menu/Hub/SIkkiShopPage.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiShopPage::Construct(const FArguments& InArgs)
{
	Catalog = InArgs._Catalog;
	Inventory = InArgs._Inventory;

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(this, &SIkkiShopPage::GetTitle)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox)
				.WidthOverride(760.f)
				.MaxDesiredHeight(380.f)
				[
					SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(ItemList, SVerticalBox) ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
			[
				SNew(STextBlock).Text(this, &SIkkiShopPage::GetStatusText).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(SIkkiButton).Text(InArgs._BackText).OnClicked(InArgs._OnBack)
			]
		]
	];
}

void SIkkiShopPage::BuyItem(FName ItemId)
{
	UIkkiInventory* Owner = Inventory.Get();
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(ItemId) : nullptr;
	if (!Owner || !Item)
	{
		return;
	}
	switch (Owner->Buy(*Item))
	{
	case UIkkiInventory::EBuyResult::Bought:
		LastResult = FString::Printf(TEXT("%s achet\u00E9, rang\u00E9 dans le sac."), *Item->Name);
		break;
	case UIkkiInventory::EBuyResult::NotEnoughCredits:
		LastResult = TEXT("Pas assez de cr\u00E9dits.");
		break;
	case UIkkiInventory::EBuyResult::BagFull:
		LastResult = TEXT("Le sac est plein.");
		break;
	}
}

FText SIkkiShopPage::GetStatusText() const
{
	const UIkkiInventory* Owner = Inventory.Get();
	const FString Credits = Owner ? FString::Printf(TEXT("Cr\u00E9dits : %d"), Owner->GetCredits()) : FString();
	return FText::FromString(LastResult.IsEmpty() ? Credits : Credits + TEXT("  -  ") + LastResult);
}

void SIkkiShopPage::ShowType(int32 ItemType)
{
	const EIkkiItemType Type = static_cast<EIkkiItemType>(ItemType);
	ShowItems(TEXT("Boutique : ") + UIkkiItemCatalog::GetTypeName(Type), { Type });
}

void SIkkiShopPage::ShowItems(const FString& ShopName, const TArray<EIkkiItemType>& Types)
{
	LastResult.Reset();
	Title = FText::FromString(ShopName.ToUpper());
	ItemList->ClearChildren();

	const UIkkiItemCatalog* Items = Catalog.Get();
	if (!Items)
	{
		return;
	}
	for (const EIkkiItemType Type : Types)
	{
		for (const FIkkiItemDefinition& Item : Items->GetAll())
		{
			if (Item.Type == Type)
			{
				ItemList->AddSlot().AutoHeight().Padding(0.f, 3.f)[ MakeItemRow(Item) ];
			}
		}
	}
}

TSharedRef<SWidget> SIkkiShopPage::MakeItemRow(const FIkkiItemDefinition& Item)
{
	const FString ForClass = IkkiAircraftClass::DescribeClasses(Item.AircraftClasses);
	// Objet qui ne va pas avec l'armure montée : grisé.
	const bool bFits = !Inventory.IsValid() || Inventory->FitsAircraft(Item);
	const FLinearColor Dim(1.f, 1.f, 1.f, bFits ? 1.f : 0.35f);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SBox).WidthOverride(28.f).HeightOverride(28.f)
			[
				SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(Item.Color * Dim)
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("%s  (%s, niv. %d) : %s"), *Item.Name, *ForClass, Item.Level, *IkkiItemEffects::GetEffectText(Item))))
			.ToolTipText(FText::FromString(Item.Description))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text() * Dim)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Item.Price)))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Accent() * Dim)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("Acheter")))
			.Width(120.f)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShopPage::BuyItem, Item.Id))
		];
}
