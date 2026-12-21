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
		const FString ForClass = Item.AircraftClass == TEXT('*') ? FString(TEXT("tous")) : IkkiAircraftClass::GetName(Item.AircraftClass);
		// Objet d'une autre classe que son avion : grisé.
		const bool bFits = !Inventory.IsValid() || Item.FitsClass(Inventory->GetAircraftClass());
		const FLinearColor Dim(1.f, 1.f, 1.f, bFits ? 1.f : 0.35f);
		ItemList->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			SNew(SHorizontalBox)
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
		];
	}
}
