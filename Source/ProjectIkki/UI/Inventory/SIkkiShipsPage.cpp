#include "UI/Inventory/SIkkiShipsPage.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgression.h"
#include "UI/Inventory/IkkiItemInfo.h"
#include "UI/Inventory/SIkkiShipSheetView.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiShipsPage::Construct(const FArguments& InArgs)
{
	bCanChange = InArgs._CanChange;
	ChildSlot[ SAssignNew(Browser, SIkkiShopBrowser) ];
	if (!InArgs._GameInstance)
	{
		return;
	}
	Inventory = InArgs._GameInstance->GetSubsystem<UIkkiInventory>();
	Catalog = InArgs._GameInstance->GetSubsystem<UIkkiItemCatalog>();
	Progression = InArgs._GameInstance->GetSubsystem<UIkkiProgression>();

	const TArray<FIkkiOwnedShip>& Ships = Inventory->GetShips();
	for (int32 Index = 0; Index < Ships.Num(); ++Index)
	{
		if (const FIkkiItemDefinition* Ship = Catalog->Find(Ships[Index].Id))
		{
			AddShipCard(Index, *Ship);
		}
	}
	SelectShip(Inventory->GetCurrentShipIndex());
}

void SIkkiShipsPage::AddShipCard(int32 ShipIndex, const FIkkiItemDefinition& Ship)
{
	Browser->AddCard(
		SNew(SIkkiCard)
		.ToolTip(IkkiItemInfo::MakeToolTip(Ship.Id, Inventory.Get()))
		.Icon(SIkkiShopBrowser::MakeItemIcon(Ship, SIkkiShopBrowser::CardIconSize))
		.Name(FText::FromString(MakeShipName(*Inventory, ShipIndex, Ship)))
		.Corner(FText::FromString(IkkiLevelText::Make(Ship.Level)))
		.Bottom_Lambda([this, ShipIndex]() { return FText::FromString(IsCurrent(ShipIndex) ? TEXT("En service") : TEXT("Au hangar")); })
		.IsSelected_Lambda([this, ShipIndex]() { return SelectedIndex == ShipIndex; })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipsPage::ClickShip, ShipIndex)));
}

FString SIkkiShipsPage::MakeShipName(const UIkkiInventory& Inventory, int32 ShipIndex, const FIkkiItemDefinition& Ship)
{
	if (Inventory.CountShips(Ship.Id) < 2)
	{
		return Ship.Name;
	}
	int32 Number = 0;
	for (int32 Index = 0; Index <= ShipIndex; ++Index)
	{
		Number += Inventory.GetShips()[Index].Id == Ship.Id ? 1 : 0;
	}
	return FString::Printf(TEXT("%s n\u00B0%d"), *Ship.Name, Number);
}

bool SIkkiShipsPage::IsCurrent(int32 ShipIndex) const
{
	return Inventory.IsValid() && Inventory->GetCurrentShipIndex() == ShipIndex;
}

void SIkkiShipsPage::SelectShip(int32 ShipIndex)
{
	const bool bValid = Catalog.IsValid() && Inventory.IsValid() && Inventory->GetShips().IsValidIndex(ShipIndex);
	const FIkkiItemDefinition* Ship = bValid ? Catalog->Find(Inventory->GetShips()[ShipIndex].Id) : nullptr;
	if (!Ship)
	{
		return;
	}
	SelectedIndex = ShipIndex;
	const bool bCurrent = IsCurrent(ShipIndex);
	const TCHAR* Footer = bCurrent ? TEXT("Tu pilotes ce vaisseau") : TEXT("On change de vaisseau en ville");
	Browser->SetDetail(SIkkiShopBrowser::MakeDetail(*Ship, MakeShipDetails(ShipIndex, *Ship), FText::FromString(Footer), nullptr, FSimpleDelegate()));
}

void SIkkiShipsPage::ClickShip(int32 ShipIndex)
{
	// En ville, le vaisseau cliqué est celui qu'on garde ; en vol, on regarde seulement sa fiche.
	if (bCanChange && Inventory.IsValid())
	{
		Inventory->PilotShip(ShipIndex);
	}
	SelectShip(ShipIndex);
}

TSharedRef<SWidget> SIkkiShipsPage::MakeShipDetails(int32 ShipIndex, const FIkkiItemDefinition& Ship) const
{
	TArray<FString> Parts;
	for (const FName PartId : Inventory->GetShipParts(ShipIndex))
	{
		const FIkkiItemDefinition* Part = PartId == Ship.Id ? nullptr : Catalog->Find(PartId);
		if (Part)
		{
			Parts.Add(Part->Name);
		}
	}
	const FString PartsText = Parts.IsEmpty() ? FString(TEXT("aucune pi\u00E8ce")) : FString::Join(Parts, TEXT(", "));

	return SNew(SScrollBox)
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 6.f)
		[
			SIkkiShopBrowser::MakeLine(FText::FromString(TEXT("Ton niveau de pilote")),
				FText::FromString(IkkiLevelText::Make(Progression.IsValid() ? Progression->GetLevel() : 1)))
		]
		+ SScrollBox::Slot().Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(SIkkiShipSheetView).GameInstance(Inventory->GetGameInstance()).ShipId(Ship.Id)
		]
		+ SScrollBox::Slot()
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("Mont\u00E9 : %s"), *PartsText)))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
			.AutoWrapText(true)
		];
}
