#include "UI/Town/SIkkiShopPage.h"

#include "Data/IkkiTownShop.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/SIkkiItemBrowser.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Town/IkkiShopPurchase.h"
#include "UI/Town/IkkiShopWidgets.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"

void SIkkiShopPage::Construct(const FArguments& InArgs)
{
	Catalog = InArgs._Catalog;
	Inventory = InArgs._Inventory;
	if (!InArgs._Shop || !InArgs._Catalog || !InArgs._Inventory)
	{
		return;
	}

	TArray<FIkkiBrowserEntry> Entries;
	TArray<FText> Prices;
	TArray<bool> Dimmed;
	// Ouvre sur le premier objet utile au pilote, et autre que ce qu'il a pour avoir quelque chose à comparer.
	int32 First = INDEX_NONE;
	for (const EIkkiItemType Type : InArgs._Shop->ItemTypes)
	{
		for (const FIkkiItemDefinition& Item : InArgs._Catalog->GetAll())
		{
			if (Item.Type != Type)
			{
				continue;
			}
			const bool bDimmed = DoesNotFit(*InArgs._Inventory, Item);
			if (First == INDEX_NONE && !bDimmed && !InArgs._Inventory->GetEquippedIds().Contains(Item.Id))
			{
				First = Entries.Num();
			}
			Entries.Add({ Item.Id, Item.Name });
			Prices.Add(IkkiShopPurchase::GetPriceText(InArgs._Inventory, Item));
			Dimmed.Add(bDimmed);
		}
	}

	TSharedPtr<SIkkiItemBrowser> Browser;
	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._Inventory)
		.Centered(true)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SAssignNew(Browser, SIkkiItemBrowser)
			.GameInstance(InArgs._Inventory->GetGameInstance())
			.Entries(Entries)
			.Bottom([Prices](int32 Index) { return Prices[Index]; })
			.IsDimmed([Dimmed](int32 Index) { return Dimmed[Index]; })
			.MakeFooter([this, Entries](int32 Index) -> TSharedRef<SWidget>
			{
				const FIkkiItemDefinition* Item = Catalog.IsValid() && Inventory.IsValid() ? Catalog->Find(Entries[Index].ItemId) : nullptr;
				return Item ? MakeFooter(*Item) : SNullWidget::NullWidget;
			})
		]
	];
	Browser->Select(FMath::Max(First, 0));
}

bool SIkkiShopPage::DoesNotFit(const UIkkiInventory& Inventory, const FIkkiItemDefinition& Item)
{
	const bool bPart = Item.Type != EIkkiItemType::Ship && Item.Type != EIkkiItemType::Material;
	return !Inventory.HasLevelFor(Item) || (bPart && !Inventory.FitsAircraft(Item));
}

TSharedRef<SWidget> SIkkiShopPage::MakeFooter(const FIkkiItemDefinition& Item)
{
	// Un vaisseau peut s'acheter plusieurs fois : chaque exemplaire garde ses pièces.
	const bool bShip = Item.Type == EIkkiItemType::Ship;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			IkkiShopWidgets::MakeLine(FText::FromString(bShip ? TEXT("Dans ton hangar") : TEXT("Dans ton sac")),
				TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id = Item.Id, bShip]()
				{
					const UIkkiInventory* Owner = WeakInventory.Get();
					return FText::AsNumber(!Owner ? 0 : bShip ? Owner->CountShips(Id) : Owner->CountOf(Id));
				}))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			IkkiShopWidgets::MakeAction(IkkiShopPurchase::GetPriceText(Inventory.Get(), Item), Inventory->HasLevelFor(Item) ? TEXT("Acheter") : nullptr,
				FSimpleDelegate::CreateSP(this, &SIkkiShopPage::BuyItem, Item.Id))
		];
}

void SIkkiShopPage::BuyItem(FName ItemId)
{
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(ItemId) : nullptr;
	if (Item && Inventory.IsValid())
	{
		LastResult = IkkiShopPurchase::Buy(*Inventory, *Item);
	}
}
