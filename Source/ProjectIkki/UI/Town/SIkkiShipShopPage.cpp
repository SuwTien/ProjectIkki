#include "UI/Town/SIkkiShipShopPage.h"

#include "Core/IkkiLevelText.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/SIkkiShipCompareView.h"
#include "UI/Inventory/SIkkiShipPortrait.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Town/IkkiShopPurchase.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float ShipShopHeight = 720.f;
	constexpr float ShipShopListWidth = 372.f;
	constexpr float ShipShopDetailWidth = 500.f;
	constexpr float ShipShopStatsWidth = 520.f;
	constexpr float ShipShopPortraitSize = 380.f;
	constexpr float ShipShopRowIconSize = 60.f;
	/** Deux filtres de front. */
	constexpr float ShipShopFilterWidth = (ShipShopListWidth - IkkiUiStyle::Spacing) * 0.5f;
}

void SIkkiShipShopPage::Construct(const FArguments& InArgs)
{
	Catalog = InArgs._Catalog;
	Inventory = InArgs._Inventory;
	if (!InArgs._Catalog || !InArgs._Inventory)
	{
		return;
	}
	for (const FIkkiItemDefinition& Item : InArgs._Catalog->GetAll())
	{
		if (Item.Type == EIkkiItemType::Ship)
		{
			ShipIds.Add(Item.Id);
		}
	}

	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._Inventory)
		.Centered(true)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SNew(SBox).HeightOverride(ShipShopHeight)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(ShipShopListWidth)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ MakeFilters() ]
						+ SVerticalBox::Slot().FillHeight(1.f)[ MakeShipList() ]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::PanelPadding, 0.f)
				[
					SAssignNew(DetailBox, SBox).WidthOverride(ShipShopDetailWidth)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(ShipShopStatsWidth)
					[
						SAssignNew(CompareView, SIkkiShipCompareView).GameInstance(InArgs._Inventory->GetGameInstance())
					]
				]
			]
		]
	];

	// Ouvre sur un vaisseau à portée du pilote, et autre que le sien pour avoir quelque chose à comparer.
	const FName* First = ShipIds.FindByPredicate([this](FName Id)
	{
		return Id != Inventory->GetCurrentShipId() && Inventory->HasLevelFor(*FindShip(Id));
	});
	SelectShip(First ? *First : ShipIds.IsEmpty() ? FName() : ShipIds[0]);
}

TSharedRef<SWidget> SIkkiShipShopPage::MakeFilters()
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			MakeFilterButton(TEXT("Tous"), TEXT("*"), ShipShopListWidth)
		];
	TSharedPtr<SHorizontalBox> Row;
	for (const TCHAR Class : IkkiAircraftClass::All)
	{
		const bool bFirstOfRow = !Row.IsValid();
		if (bFirstOfRow)
		{
			Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)[ SAssignNew(Row, SHorizontalBox) ];
		}
		Row->AddSlot().AutoWidth().Padding(bFirstOfRow ? 0.f : IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
		[
			MakeFilterButton(IkkiAircraftClass::GetName(Class), FString::Chr(Class), ShipShopFilterWidth)
		];
		if (!bFirstOfRow)
		{
			Row.Reset();
		}
	}
	return Rows;
}

TSharedRef<SWidget> SIkkiShipShopPage::MakeFilterButton(const FString& Label, const FString& Classes, float Width)
{
	return SNew(SIkkiButton)
		.Text(FText::FromString(Label))
		.Width(Width)
		.IsSelected_Lambda([this, Classes]() { return Filter == Classes; })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipShopPage::SetFilter, Classes));
}

TSharedRef<SWidget> SIkkiShipShopPage::MakeShipList()
{
	const TSharedRef<SScrollBox> List = SNew(SScrollBox);
	for (const FName Id : ShipIds)
	{
		const FIkkiItemDefinition& Ship = *FindShip(Id);
		List->AddSlot().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SIkkiCard)
			.Row(true)
			.Icon(SIkkiShopBrowser::MakeItemIcon(Ship, ShipShopRowIconSize))
			.Name(FText::FromString(Ship.Name))
			.Corner(FText::FromString(IkkiLevelText::Make(Ship.Level)))
			.Bottom(IkkiShopPurchase::GetPriceText(Inventory.Get(), Ship))
			.IsSelected_Lambda([this, Id]() { return SelectedId == Id; })
			.IsDimmed(!Inventory->HasLevelFor(Ship))
			.Visibility_Lambda([this, Id]() { return PassesFilter(Id) ? EVisibility::Visible : EVisibility::Collapsed; })
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipShopPage::SelectShip, Id))
		];
	}
	return List;
}

TSharedRef<SWidget> SIkkiShipShopPage::MakeDetail(const FIkkiItemDefinition& Ship)
{
	const FName Id = Ship.Id;
	TSharedRef<SWidget> BuyButton = SNullWidget::NullWidget;
	if (Inventory->HasLevelFor(Ship))
	{
		BuyButton = SNew(SIkkiButton).Text(FText::FromString(TEXT("Acheter"))).Primary(true).Width(180.f)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipShopPage::BuyShip, Id));
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("%s %s"), *Ship.Name, *IkkiLevelText::Make(Ship.Level))))
			.Font(IkkiUiStyle::HeadingFont())
			.ColorAndOpacity(IkkiUiStyle::Accent())
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SIkkiShipPortrait).Size(ShipShopPortraitSize).Ship_Lambda([this, Id]() { return FindShip(Id); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing)
		[
			SNew(STextBlock).Text(FText::FromString(Ship.Description)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			.Justification(ETextJustify::Center).AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f)[ SNew(SSpacer) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			// Le même vaisseau peut s'acheter plusieurs fois : chaque exemplaire garde ses pièces.
			SIkkiShopBrowser::MakeLine(FText::FromString(TEXT("Dans ton hangar")), TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id]()
			{
				return FText::AsNumber(WeakInventory.IsValid() ? WeakInventory->CountShips(Id) : 0);
			}))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(IkkiShopPurchase::GetPriceText(Inventory.Get(), Ship)).Font(IkkiUiStyle::HeadingFont()).ColorAndOpacity(IkkiUiStyle::Accent())
			]
			+ SHorizontalBox::Slot().AutoWidth()[ BuyButton ]
		];
}

bool SIkkiShipShopPage::PassesFilter(FName ShipId) const
{
	const FIkkiItemDefinition* Ship = FindShip(ShipId);
	return Ship && IkkiClassListFits(Filter, Ship->AircraftClasses);
}

void SIkkiShipShopPage::SetFilter(FString Classes)
{
	Filter = Classes;
	if (!PassesFilter(SelectedId))
	{
		const FName* First = ShipIds.FindByPredicate([this](FName Id) { return PassesFilter(Id); });
		SelectShip(First ? *First : SelectedId);
	}
}

void SIkkiShipShopPage::SelectShip(FName ShipId)
{
	if (const FIkkiItemDefinition* Ship = FindShip(ShipId))
	{
		SelectedId = ShipId;
		DetailBox->SetContent(MakeDetail(*Ship));
		CompareView->Show(ShipId);
	}
}

void SIkkiShipShopPage::BuyShip(FName ShipId)
{
	const FIkkiItemDefinition* Ship = FindShip(ShipId);
	if (Ship && Inventory.IsValid())
	{
		LastResult = IkkiShopPurchase::Buy(*Inventory, *Ship);
	}
}

const FIkkiItemDefinition* SIkkiShipShopPage::FindShip(FName ShipId) const
{
	return Catalog.IsValid() ? Catalog->Find(ShipId) : nullptr;
}
