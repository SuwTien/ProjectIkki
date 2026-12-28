#include "UI/Town/SIkkiShopWindow.h"

#include "Data/IkkiTownShop.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "Network/IkkiWarpComponent.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/SIkkiAircraftWindow.h"
#include "UI/Skills/SIkkiSkillsPage.h"
#include "UI/Town/SIkkiChestPage.h"
#include "UI/Town/SIkkiSellPage.h"
#include "UI/Town/SIkkiShipShopPage.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "UI/Town/SIkkiShopPage.h"
#include "UI/Town/SIkkiSupplyPage.h"
#include "UI/Town/SIkkiWarpPage.h"
#include "UI/Town/SIkkiWorkshopPage.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	TSharedRef<SWidget> MakeShopCloseButton(const FSimpleDelegate& OnClose)
	{
		return SNew(SIkkiButton).Text(FText::FromString(TEXT("Fermer"))).OnClicked(OnClose);
	}

	/** Ferme la boutique puis part : le voyage d'un groupe passe par le même chemin que les portails. */
	FIkkiOnWarpChosen MakeShopWarp(const APawn* Pawn, const FSimpleDelegate& OnClose)
	{
		return FIkkiOnWarpChosen::CreateLambda([WeakPawn = TWeakObjectPtr<const APawn>(Pawn), OnClose](int32 Zone)
		{
			const AController* Controller = WeakPawn.IsValid() ? WeakPawn->GetController() : nullptr;
			TWeakObjectPtr<UIkkiWarpComponent> Warp = Controller ? Controller->FindComponentByClass<UIkkiWarpComponent>() : nullptr;
			OnClose.ExecuteIfBound(); // Peut détruire cette page : ne plus rien lire d'elle ensuite.
			if (Warp.IsValid())
			{
				Warp->RequestWarp(Zone);
			}
		});
	}
}

void SIkkiShopWindow::Construct(const FArguments& InArgs)
{
	if (InArgs._GameInstance && InArgs._Shop)
	{
		ChildSlot[ MakePage(InArgs) ];
	}
}

TSharedRef<SWidget> SIkkiShopWindow::MakePage(const FArguments& InArgs)
{
	UGameInstance* GameInstance = InArgs._GameInstance;
	const FIkkiTownShop& Shop = *InArgs._Shop;
	UIkkiInventory* Inventory = GameInstance->GetSubsystem<UIkkiInventory>();
	UIkkiItemCatalog* Catalog = GameInstance->GetSubsystem<UIkkiItemCatalog>();

	auto MakeFramed = [&](const TSharedRef<SWidget>& Content) -> TSharedRef<SWidget>
	{
		return SNew(SIkkiShopFrame).Shop(&Shop).Inventory(Inventory).OnClose(InArgs._OnClose)[ Content ];
	};

	switch (Shop.Kind)
	{
	case EIkkiShopKind::Skills:
		return MakeFramed(SNew(SIkkiSkillsPage).GameInstance(GameInstance).AtHangar(true));

	case EIkkiShopKind::Chest:
		return MakeFramed(SNew(SIkkiChestPage).Inventory(Inventory));

	case EIkkiShopKind::Sell:
		return SNew(SIkkiSellPage).Inventory(Inventory).Catalog(Catalog).OnClose(InArgs._OnClose);

	case EIkkiShopKind::Workshop:
		return SNew(SIkkiWorkshopPage).Shop(&Shop).Inventory(Inventory).Catalog(Catalog).Recipes(GameInstance->GetSubsystem<UIkkiRecipeCatalog>()).OnClose(InArgs._OnClose);

	case EIkkiShopKind::Hangar:
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SAssignNew(AircraftWindow, SIkkiAircraftWindow).GameInstance(GameInstance).Pawn(InArgs._Pawn).AtHangar(true)
				.InitialTab(SIkkiAircraftWindow::TabShips)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f)
			[
				MakeShopCloseButton(InArgs._OnClose)
			];

	case EIkkiShopKind::Warp:
		return MakeFramed(SNew(SIkkiWarpPage).GameInstance(GameInstance).OnChosen(MakeShopWarp(InArgs._Pawn, InArgs._OnClose)));

	case EIkkiShopKind::Supply:
		return MakeFramed(SNew(SIkkiSupplyPage).GameInstance(GameInstance));

	default:
		if (Shop.ItemTypes.Contains(EIkkiItemType::Ship))
		{
			return SNew(SIkkiShipShopPage).Shop(&Shop).Catalog(Catalog).Inventory(Inventory).OnClose(InArgs._OnClose);
		}
		return SNew(SIkkiShopPage).Shop(&Shop).Catalog(Catalog).Inventory(Inventory).OnClose(InArgs._OnClose);
	}
}
