#include "UI/Town/SIkkiShopWindow.h"

#include "Data/IkkiTownShop.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "UI/Menu/Hub/SIkkiSellPage.h"
#include "UI/Menu/Hub/SIkkiShopPage.h"
#include "UI/Menu/Hub/SIkkiWorkshopPage.h"
#include "UI/SIkkiAircraftWindow.h"
#include "UI/Skills/SIkkiSkillsPage.h"
#include "UI/Town/SIkkiChestPage.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	const TCHAR* const ShopCloseText = TEXT("Fermer");

	TSharedRef<SWidget> MakeShopCloseButton(const FSimpleDelegate& OnClose)
	{
		return SNew(SIkkiButton).Text(FText::FromString(ShopCloseText)).OnClicked(OnClose);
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
	const FText CloseText = FText::FromString(ShopCloseText);

	switch (Shop.Kind)
	{
	case EIkkiShopKind::Skills:
		return MakeShopPanel(Shop.Name, SNew(SIkkiSkillsPage).GameInstance(GameInstance).AtHangar(true), InArgs._OnClose);

	case EIkkiShopKind::Chest:
		return MakeShopPanel(Shop.Name, SNew(SIkkiChestPage).Inventory(Inventory), InArgs._OnClose);

	case EIkkiShopKind::Sell:
		return SNew(SIkkiSellPage).Inventory(Inventory).Catalog(Catalog).BackText(CloseText).OnBack(InArgs._OnClose);

	case EIkkiShopKind::Workshop:
		return SNew(SIkkiWorkshopPage).Inventory(Inventory).Catalog(Catalog).Recipes(GameInstance->GetSubsystem<UIkkiRecipeCatalog>())
			.BackText(CloseText).OnBack(InArgs._OnClose);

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

	default:
	{
		const TSharedRef<SIkkiShopPage> Page = SNew(SIkkiShopPage).Catalog(Catalog).Inventory(Inventory).BackText(CloseText).OnBack(InArgs._OnClose);
		Page->ShowItems(Shop.Name, Shop.ItemTypes);
		return Page;
	}
	}
}
