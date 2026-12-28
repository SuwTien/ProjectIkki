#include "UI/Town/SIkkiShipShopPage.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/SIkkiShipBrowser.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Town/IkkiShopPurchase.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiShipShopPage::Construct(const FArguments& InArgs)
{
	Catalog = InArgs._Catalog;
	Inventory = InArgs._Inventory;
	if (!InArgs._Catalog || !InArgs._Inventory)
	{
		return;
	}

	TArray<FIkkiShipEntry> Entries;
	TArray<FText> Prices;
	// Ouvre sur un vaisseau à portée du pilote, et autre que le sien pour avoir quelque chose à comparer.
	int32 First = INDEX_NONE;
	for (const FIkkiItemDefinition& Item : InArgs._Catalog->GetAll())
	{
		if (Item.Type != EIkkiItemType::Ship)
		{
			continue;
		}
		const bool bHasLevel = InArgs._Inventory->HasLevelFor(Item);
		if (First == INDEX_NONE && bHasLevel && Item.Id != InArgs._Inventory->GetCurrentShipId())
		{
			First = Entries.Num();
		}
		Entries.Add({ Item.Id, Item.Name, !bHasLevel });
		Prices.Add(IkkiShopPurchase::GetPriceText(InArgs._Inventory, Item));
	}

	TSharedPtr<SIkkiShipBrowser> Browser;
	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._Inventory)
		.Centered(true)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SAssignNew(Browser, SIkkiShipBrowser)
			.GameInstance(InArgs._Inventory->GetGameInstance())
			.Ships(Entries)
			.Bottom([Prices](int32 Index) { return Prices[Index]; })
			.MakeFooter([this, Entries](int32 Index) -> TSharedRef<SWidget>
			{
				const FIkkiItemDefinition* Ship = Catalog.IsValid() && Inventory.IsValid() ? Catalog->Find(Entries[Index].ShipId) : nullptr;
				return Ship ? MakeFooter(*Ship) : SNullWidget::NullWidget;
			})
		]
	];
	Browser->Select(FMath::Max(First, 0));
}

TSharedRef<SWidget> SIkkiShipShopPage::MakeFooter(const FIkkiItemDefinition& Ship)
{
	TSharedRef<SWidget> BuyButton = SNullWidget::NullWidget;
	if (Inventory->HasLevelFor(Ship))
	{
		BuyButton = SNew(SIkkiButton).Text(FText::FromString(TEXT("Acheter"))).Primary(true).Width(180.f)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipShopPage::BuyShip, Ship.Id));
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			// Le même vaisseau peut s'acheter plusieurs fois : chaque exemplaire garde ses pièces.
			SIkkiShopBrowser::MakeLine(FText::FromString(TEXT("Dans ton hangar")), TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id = Ship.Id]()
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

void SIkkiShipShopPage::BuyShip(FName ShipId)
{
	const FIkkiItemDefinition* Ship = Catalog.IsValid() ? Catalog->Find(ShipId) : nullptr;
	if (Ship && Inventory.IsValid())
	{
		LastResult = IkkiShopPurchase::Buy(*Inventory, *Ship);
	}
}
