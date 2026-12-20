#include "UI/Menu/Hub/SIkkiShopPage.h"

#include "Inventory/IkkiItemCatalog.h"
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

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(this, &SIkkiShopPage::GetTitle)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox)
				.WidthOverride(620.f)
				.MaxDesiredHeight(380.f)
				[
					SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(ItemList, SVerticalBox) ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Retour au hangar"))).OnClicked(InArgs._OnBack)
			]
		]
	];
}

void SIkkiShopPage::ShowType(int32 ItemType)
{
	const EIkkiItemType Type = static_cast<EIkkiItemType>(ItemType);
	Title = FText::FromString(FString::Printf(TEXT("BOUTIQUE : %s"), *UIkkiItemCatalog::GetTypeName(Type).ToUpper()));
	ItemList->ClearChildren();

	const UIkkiItemCatalog* Items = Catalog.Get();
	if (!Items)
	{
		return;
	}
	for (const FIkkiItemDefinition& Item : Items->GetAll())
	{
		if (Item.Type != Type)
		{
			continue;
		}
		const FString ForClass = Item.AircraftClass == TEXT('*') ? FString(TEXT("tous")) : FString::Chr(Item.AircraftClass);
		ItemList->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SBox).WidthOverride(28.f).HeightOverride(28.f)
				[
					SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(Item.Color)
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%s  (avion %s, niv. %d)"), *Item.Name, *ForClass, Item.Level)))
				.ToolTipText(FText::FromString(Item.Description))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Item.Price)))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Accent())
			]
		];
	}
}
