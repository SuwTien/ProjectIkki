#include "UI/Town/SIkkiShopPage.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiTownShop.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/SBoxPanel.h"

void SIkkiShopPage::Construct(const FArguments& InArgs)
{
	Catalog = InArgs._Catalog;
	Inventory = InArgs._Inventory;

	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._Inventory)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SAssignNew(Browser, SIkkiShopBrowser)
		]
	];

	if (!InArgs._Shop || !InArgs._Catalog)
	{
		return;
	}
	FName FirstId, FirstFittingId;
	for (const EIkkiItemType Type : InArgs._Shop->ItemTypes)
	{
		for (const FIkkiItemDefinition& Item : InArgs._Catalog->GetAll())
		{
			if (Item.Type != Type)
			{
				continue;
			}
			AddItemCard(Item);
			FirstId = FirstId.IsNone() ? Item.Id : FirstId;
			FirstFittingId = FirstFittingId.IsNone() && !DoesNotFit(Item.Id) ? Item.Id : FirstFittingId;
		}
	}
	// Ouvre sur le premier objet qui va à l'avion.
	SelectItem(FirstFittingId.IsNone() ? FirstId : FirstFittingId);
}

void SIkkiShopPage::AddItemCard(const FIkkiItemDefinition& Item)
{
	const FName Id = Item.Id;
	const FString Corner = Item.Type == EIkkiItemType::Material ? FString(TEXT("Mat\u00E9riau")) : IkkiLevelText::Make(Item.Level);
	Browser->AddCard(
		SNew(SIkkiCard)
		.Icon(SIkkiShopBrowser::MakeItemIcon(Item, SIkkiShopBrowser::CardIconSize))
		.Name(FText::FromString(Item.Name))
		.Corner(FText::FromString(Corner))
		.Bottom(FText::FromString(FString::Printf(TEXT("%d cr\u00E9dits"), Item.Price)))
		.IsSelected_Lambda([this, Id]() { return SelectedId == Id; })
		.IsDimmed_Lambda([this, Id]() { return DoesNotFit(Id); })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShopPage::SelectItem, Id)));
}

bool SIkkiShopPage::DoesNotFit(FName ItemId) const
{
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(ItemId) : nullptr;
	return Item && Inventory.IsValid() && !Inventory->FitsAircraft(*Item);
}

void SIkkiShopPage::SelectItem(FName ItemId)
{
	const FIkkiItemDefinition* Item = Catalog.IsValid() ? Catalog->Find(ItemId) : nullptr;
	if (!Item)
	{
		return;
	}
	SelectedId = ItemId;
	Browser->SetDetail(SIkkiShopBrowser::MakeDetail(*Item, MakeComparison(*Item), Item->Price, TEXT("Acheter"),
		FSimpleDelegate::CreateSP(this, &SIkkiShopPage::BuyItem, ItemId)));
}

TSharedRef<SWidget> SIkkiShopPage::MakeComparison(const FIkkiItemDefinition& Item) const
{
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	auto AddLine = [&Lines](const TCHAR* Label, const TAttribute<FText>& Value)
	{
		Lines->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ SIkkiShopBrowser::MakeLine(FText::FromString(Label), Value) ];
	};

	if (Item.Type < EIkkiItemType::Material)
	{
		AddLine(TEXT("Effet"), FText::FromString(IkkiItemEffects::GetEffectText(Item)));
		const FIkkiSlotRef Slot{ EIkkiSlotPlace::Equipment, static_cast<int32>(Item.Type) };
		const FIkkiItemDefinition* Mounted = Inventory.IsValid() ? Inventory->GetItem(Slot) : nullptr;
		AddLine(TEXT("Mont\u00E9"), FText::FromString(Mounted ? IkkiItemEffects::GetEffectText(*Mounted) : FString(TEXT("rien"))));
	}
	AddLine(TEXT("Dans ton sac"), TAttribute<FText>::CreateLambda([WeakInventory = Inventory, Id = Item.Id]()
	{
		return FText::AsNumber(WeakInventory.IsValid() ? WeakInventory->CountOf(Id) : 0);
	}));
	return Lines;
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
