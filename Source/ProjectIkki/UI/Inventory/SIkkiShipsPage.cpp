#include "UI/Inventory/SIkkiShipsPage.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Progression/IkkiProgression.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiCard.h"
#include "UI/Town/SIkkiShopBrowser.h"
#include "Widgets/SBoxPanel.h"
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

	for (const FIkkiOwnedShip& Owned : Inventory->GetShips())
	{
		if (const FIkkiItemDefinition* Ship = Catalog->Find(Owned.Id))
		{
			AddShipCard(*Ship);
		}
	}
	SelectShip(Inventory->GetCurrentShipId());
}

void SIkkiShipsPage::AddShipCard(const FIkkiItemDefinition& Ship)
{
	const FName Id = Ship.Id;
	Browser->AddCard(
		SNew(SIkkiCard)
		.Icon(SIkkiShopBrowser::MakeItemIcon(Ship, SIkkiShopBrowser::CardIconSize))
		.Name(FText::FromString(Ship.Name))
		.Corner(FText::FromString(IkkiLevelText::Make(Ship.Level)))
		.Bottom_Lambda([this, Id]() { return FText::FromString(IsCurrent(Id) ? TEXT("En service") : TEXT("Au hangar")); })
		.IsSelected_Lambda([this, Id]() { return SelectedId == Id; })
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiShipsPage::SelectShip, Id)));
}

bool SIkkiShipsPage::IsCurrent(FName ShipId) const
{
	return Inventory.IsValid() && Inventory->GetCurrentShipId() == ShipId;
}

void SIkkiShipsPage::SelectShip(FName ShipId)
{
	const FIkkiItemDefinition* Ship = Catalog.IsValid() ? Catalog->Find(ShipId) : nullptr;
	if (!Ship)
	{
		return;
	}
	SelectedId = ShipId;
	const bool bCurrent = IsCurrent(ShipId);
	const TCHAR* Footer = bCurrent ? TEXT("En service") : bCanChange ? TEXT("Au hangar") : TEXT("On change de vaisseau en ville");
	Browser->SetDetail(SIkkiShopBrowser::MakeDetail(*Ship, MakeShipDetails(*Ship), FText::FromString(Footer),
		bCurrent || !bCanChange ? nullptr : TEXT("Piloter"), FSimpleDelegate::CreateSP(this, &SIkkiShipsPage::PilotShip, ShipId)));
}

void SIkkiShipsPage::PilotShip(FName ShipId)
{
	if (bCanChange && Inventory.IsValid() && Inventory->PilotShip(ShipId))
	{
		SelectShip(ShipId); // Le bouton laisse la place à « En service ».
	}
}

TSharedRef<SWidget> SIkkiShipsPage::MakeShipDetails(const FIkkiItemDefinition& Ship) const
{
	const TCHAR Class = IkkiAircraftClass::FromShip(Ship);
	TArray<FString> Parts;
	for (const FName PartId : Inventory->GetShipParts(Ship.Id))
	{
		const FIkkiItemDefinition* Part = PartId == Ship.Id ? nullptr : Catalog->Find(PartId);
		if (Part)
		{
			Parts.Add(Part->Name);
		}
	}
	const FString PartsText = Parts.IsEmpty() ? FString(TEXT("aucune pi\u00E8ce")) : FString::Join(Parts, TEXT(", "));

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SIkkiShopBrowser::MakeLine(FText::FromString(TEXT("Effet")), FText::FromString(IkkiItemEffects::GetEffectText(Ship)))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SIkkiShopBrowser::MakeLine(FText::FromString(FString::Printf(TEXT("Ton niveau de %s"), *IkkiAircraftClass::GetName(Class).ToLower())),
				FText::FromString(IkkiLevelText::Make(Progression.IsValid() ? Progression->GetLevel(Class) : 1)))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("Mont\u00E9 : %s"), *PartsText)))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
			.AutoWrapText(true)
		];
}
