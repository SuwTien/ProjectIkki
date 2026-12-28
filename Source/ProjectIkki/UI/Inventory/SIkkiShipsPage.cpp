#include "UI/Inventory/SIkkiShipsPage.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgression.h"
#include "UI/Inventory/SIkkiItemBrowser.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Town/IkkiShopWidgets.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiShipsPage::Construct(const FArguments& InArgs)
{
	bCanChange = InArgs._CanChange;
	if (!InArgs._GameInstance)
	{
		return;
	}
	Inventory = InArgs._GameInstance->GetSubsystem<UIkkiInventory>();
	Catalog = InArgs._GameInstance->GetSubsystem<UIkkiItemCatalog>();
	Progression = InArgs._GameInstance->GetSubsystem<UIkkiProgression>();

	// Une ligne par exemplaire, dans l'ordre de GetShips : même place dans les deux listes.
	TArray<FIkkiBrowserEntry> Entries;
	for (const FIkkiOwnedShip& Owned : Inventory->GetShips())
	{
		const FIkkiItemDefinition* Ship = Catalog->Find(Owned.Id);
		Entries.Add(Ship ? FIkkiBrowserEntry::FromItem(*Ship, MakeShipName(*Inventory, Entries.Num(), *Ship)) : FIkkiBrowserEntry());
	}

	TSharedPtr<SIkkiItemBrowser> Browser;
	ChildSlot
	[
		SAssignNew(Browser, SIkkiItemBrowser)
		.GameInstance(InArgs._GameInstance)
		.Entries(Entries)
		.PreviewOnHover(true)
		.Bottom([this](int32 ShipIndex) { return FText::FromString(IsCurrent(ShipIndex) ? TEXT("En service") : TEXT("Au hangar")); })
		.MakeFooter([this](int32 ShipIndex) { return MakeFooter(ShipIndex); })
		.OnClicked([this](int32 ShipIndex) { PilotShip(ShipIndex); })
	];
	Browser->Select(Inventory->GetCurrentShipIndex());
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

void SIkkiShipsPage::PilotShip(int32 ShipIndex)
{
	// En ville, le vaisseau cliqué est celui qu'on garde ; en vol, on regarde seulement sa fiche.
	if (bCanChange && Inventory.IsValid())
	{
		Inventory->PilotShip(ShipIndex);
	}
}

TSharedRef<SWidget> SIkkiShipsPage::MakeFooter(int32 ShipIndex) const
{
	TArray<FString> Parts;
	for (const FIkkiItemInstance& Mounted : Inventory->GetShipParts(ShipIndex))
	{
		const FIkkiItemDefinition* Part = Catalog->Find(Mounted.Id);
		if (Part && Part->Type != EIkkiItemType::Ship)
		{
			Parts.Add(IkkiItemBonusMath::MakeName(Inventory->GetGameInstance(), *Part, Mounted.Bonuses));
		}
	}
	const FString PartsText = Parts.IsEmpty() ? FString(TEXT("aucune pi\u00E8ce")) : FString::Join(Parts, TEXT(", "));
	const TCHAR* State = IsCurrent(ShipIndex) ? TEXT("Tu pilotes ce vaisseau")
		: bCanChange ? TEXT("Clique dessus pour le piloter") : TEXT("On change de vaisseau en ville");

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("Mont\u00E9 : %s"), *PartsText)))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			IkkiShopWidgets::MakeLine(FText::FromString(TEXT("Ton niveau de pilote")),
				FText::FromString(IkkiLevelText::Make(Progression.IsValid() ? Progression->GetLevel() : 1)))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(STextBlock).Text(FText::FromString(State)).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Accent())
		];
}
