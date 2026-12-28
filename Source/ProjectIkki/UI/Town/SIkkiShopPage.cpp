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
	TArray<bool> Dimmed;
	// Ouvre sur le premier objet utile au pilote, et qu'il n'a pas déjà, pour avoir quelque chose à comparer.
	int32 First = INDEX_NONE;
	for (const EIkkiItemType Type : InArgs._Shop->ItemTypes)
	{
		for (const FIkkiItemDefinition& Item : InArgs._Catalog->GetAll())
		{
			// Un matériau sans prix ne se vend pas : les cartes se trouvent en butin.
			if (Item.Type != Type || (Item.Price <= 0 && Type == EIkkiItemType::Material))
			{
				continue;
			}
			const bool bDimmed = DoesNotFit(*InArgs._Inventory, Item);
			if (First == INDEX_NONE && !bDimmed && IkkiShopPurchase::IsForSale(InArgs._Inventory, Item)
				&& !InArgs._Inventory->IsEquipped(Item.Id))
			{
				First = Entries.Num();
			}
			Entries.Add(FIkkiBrowserEntry::FromItem(Item, Item.Name));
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
			.Bottom([this, Entries](int32 Index)
			{
				const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(Entries[Index].Id) : nullptr;
				return Item ? IkkiShopPurchase::GetPriceText(Inventory.Get(), *Item) : FText::GetEmpty();
			})
			.IsDimmed([Dimmed](int32 Index) { return Dimmed[Index]; })
			.IsOwned([this, Entries](int32 Index)
			{
				const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(Entries[Index].Id) : nullptr;
				return Item && IkkiShopPurchase::IsOwned(Inventory.Get(), *Item);
			})
			.MakeFooter([this, Entries](int32 Index) -> TSharedRef<SWidget>
			{
				const FIkkiItemDefinition* Item = Catalog.IsValid() && Inventory.IsValid() ? Catalog->Find(Entries[Index].Id) : nullptr;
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
	// Relus à chaque image : un vaisseau devient « Possédé » dès l'achat.
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	if (Item.Type != EIkkiItemType::Ship)
	{
		Lines->AddSlot().AutoHeight()
		[
			IkkiShopWidgets::MakeLine(FText::FromString(TEXT("Dans ton sac")), TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id = Item.Id]()
			{
				return FText::AsNumber(WeakInventory.IsValid() ? WeakInventory->CountOf(Id) : 0);
			}))
		];
	}
	Lines->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
	[
		IkkiShopWidgets::MakeAction(
			TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Item]() { return IkkiShopPurchase::GetPriceText(WeakInventory.Get(), Item); }),
			TEXT("Acheter"), FSimpleDelegate::CreateSP(this, &SIkkiShopPage::BuyItem, Item.Id),
			TAttribute<bool>::CreateLambda([WeakInventory = Inventory, Item]() { return IkkiShopPurchase::IsForSale(WeakInventory.Get(), Item); }),
			TAttribute<bool>::CreateLambda([WeakInventory = Inventory, Item]() { return IkkiShopPurchase::IsOwned(WeakInventory.Get(), Item); }))
	];
	return Lines;
}

void SIkkiShopPage::BuyItem(FName ItemId)
{
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(ItemId) : nullptr;
	if (Item && Inventory.IsValid())
	{
		LastResult = IkkiShopPurchase::Buy(*Inventory, *Item);
	}
}
