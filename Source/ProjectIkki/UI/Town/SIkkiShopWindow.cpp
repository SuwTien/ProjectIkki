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
#include "UI/Kit/SIkkiPanel.h"
#include "UI/SIkkiAircraftWindow.h"
#include "UI/Skills/SIkkiSkillsPage.h"
#include "UI/Town/SIkkiChestPage.h"
#include "UI/Town/SIkkiSellPage.h"
#include "UI/Town/SIkkiShopPage.h"
#include "UI/Town/SIkkiWarpPage.h"
#include "UI/Town/SIkkiWorkshopPage.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	TSharedRef<SWidget> MakeShopCloseButton(const FSimpleDelegate& OnClose)
	{
		return SNew(SIkkiButton).Text(FText::FromString(TEXT("Fermer"))).OnClicked(OnClose);
	}

	/** Panneau au nom de la boutique, avec un bouton Fermer, pour les pages qui n'ont pas le leur. */
	TSharedRef<SWidget> MakeShopPanel(const FString& Title, const TSharedRef<SWidget>& Content, const FSimpleDelegate& OnClose)
	{
		return SNew(SIkkiPanel)
			.Title(FText::FromString(Title.ToUpper()))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Content ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
				[
					MakeShopCloseButton(OnClose)
				]
			];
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

	switch (Shop.Kind)
	{
	case EIkkiShopKind::Skills:
		return MakeShopPanel(Shop.Name, SNew(SIkkiSkillsPage).GameInstance(GameInstance).AtHangar(true), InArgs._OnClose);

	case EIkkiShopKind::Chest:
		return MakeShopPanel(Shop.Name, SNew(SIkkiChestPage).Inventory(Inventory), InArgs._OnClose);

	case EIkkiShopKind::Sell:
		return SNew(SIkkiSellPage).Inventory(Inventory).Catalog(Catalog).OnClose(InArgs._OnClose);

	case EIkkiShopKind::Workshop:
		return SNew(SIkkiWorkshopPage).Inventory(Inventory).Catalog(Catalog).Recipes(GameInstance->GetSubsystem<UIkkiRecipeCatalog>()).OnClose(InArgs._OnClose);

	case EIkkiShopKind::Hangar:
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SAssignNew(AircraftWindow, SIkkiAircraftWindow).GameInstance(GameInstance).Pawn(InArgs._Pawn).AtHangar(true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f)
			[
				MakeShopCloseButton(InArgs._OnClose)
			];

	case EIkkiShopKind::Warp:
		return MakeShopPanel(Shop.Name, SNew(SIkkiWarpPage).GameInstance(GameInstance).OnChosen(MakeShopWarp(InArgs._Pawn, InArgs._OnClose)), InArgs._OnClose);

	default:
	{
		const TSharedRef<SIkkiShopPage> Page = SNew(SIkkiShopPage).Catalog(Catalog).Inventory(Inventory).OnClose(InArgs._OnClose);
		Page->ShowItems(Shop.Name, Shop.ItemTypes);
		return Page;
	}
	}
}
