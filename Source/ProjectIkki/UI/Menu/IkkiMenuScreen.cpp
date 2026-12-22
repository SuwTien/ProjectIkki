#include "UI/Menu/IkkiMenuScreen.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Network/IkkiOnlineSessions.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Menu/Hub/SIkkiHangarPage.h"
#include "UI/Menu/Hub/SIkkiShopPage.h"
#include "UI/Menu/Hub/SIkkiWorkshopPage.h"
#include "UI/Menu/Hub/SIkkiSellPage.h"
#include "Inventory/IkkiRecipeCatalog.h"
#include "UI/Menu/SIkkiJoinPage.h"
#include "UI/Menu/SIkkiMainPage.h"
#include "UI/Menu/Settings/SIkkiSettingsPage.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "World/IkkiShipPreview.h"
#include "Camera/PlayerCameraManager.h"

namespace
{
	enum EPage : int32 { MainPage = 0, JoinPageIndex = 1, SettingsPage = 2, HangarPage = 3, ShopPage = 4, WorkshopPage = 5, SellPage = 6 };

	/** Le vaisseau du hangar : devant la caméra du menu, à cette distance (cm). */
	constexpr float PreviewDistance = 1400.f;
}

void UIkkiMenuScreen::Show(APlayerController* Controller)
{
	UGameViewportClient* Viewport = Controller && Controller->GetWorld() ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}
	Owner = Controller;
	UIkkiOnlineSessions* Sessions = Controller->GetGameInstance()->GetSubsystem<UIkkiOnlineSessions>();

	SAssignNew(Pages, SWidgetSwitcher)
	+ SWidgetSwitcher::Slot()
	[
		SNew(SIkkiMainPage)
		.OnHost(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Host))
		.OnJoin(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenJoin))
		.OnSolo(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Solo))
		.OnHangar(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenHangar))
		.OnSettings(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::ShowPage, int32(SettingsPage)))
		.OnQuit(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Quit))
	]
	+ SWidgetSwitcher::Slot()
	[
		SAssignNew(JoinPage, SIkkiJoinPage)
		.Sessions(Sessions)
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::ShowPage, int32(MainPage)))
	]
	+ SWidgetSwitcher::Slot()
	[
		SNew(SIkkiSettingsPage)
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::ShowPage, int32(MainPage)))
	]
	+ SWidgetSwitcher::Slot()
	[
		SAssignNew(HangarPageWidget, SIkkiHangarPage)
		.Inventory(Controller->GetGameInstance()->GetSubsystem<UIkkiInventory>())
		.OnOpenShop(FIkkiOnOpenShop::CreateUObject(this, &UIkkiMenuScreen::OpenShop))
		.OnOpenWorkshop(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::ShowPage, int32(WorkshopPage)))
		.OnOpenSell(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::ShowPage, int32(SellPage)))
		.OnLaunch(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::TakeOff))
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::LeaveHangar))
	]
	+ SWidgetSwitcher::Slot()
	[
		SAssignNew(ShopPageWidget, SIkkiShopPage)
		.Catalog(Controller->GetGameInstance()->GetSubsystem<UIkkiItemCatalog>())
		.Inventory(Controller->GetGameInstance()->GetSubsystem<UIkkiInventory>())
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenHangar))
	]
	+ SWidgetSwitcher::Slot()
	[
		SNew(SIkkiWorkshopPage)
		.Inventory(Controller->GetGameInstance()->GetSubsystem<UIkkiInventory>())
		.Catalog(Controller->GetGameInstance()->GetSubsystem<UIkkiItemCatalog>())
		.Recipes(Controller->GetGameInstance()->GetSubsystem<UIkkiRecipeCatalog>())
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenHangar))
	]
	+ SWidgetSwitcher::Slot()
	[
		SNew(SIkkiSellPage)
		.Inventory(Controller->GetGameInstance()->GetSubsystem<UIkkiInventory>())
		.Catalog(Controller->GetGameInstance()->GetSubsystem<UIkkiItemCatalog>())
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenHangar))
	];

	Root = SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(IkkiUiStyle::Background())
		[
			Pages.ToSharedRef()
		];

	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 10);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Root);
	Controller->SetInputMode(InputMode);
	Controller->bShowMouseCursor = true;
}

void UIkkiMenuScreen::Hide()
{
	APlayerController* Controller = Owner.Get();
	UGameViewportClient* Viewport = Controller && Controller->GetWorld() ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && Root.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	ShowShipPreview(false);
	Root.Reset();
	Pages.Reset();
	JoinPage.Reset();
	ShopPageWidget.Reset();
	HangarPageWidget.Reset();
}

void UIkkiMenuScreen::ShowPage(int32 Index)
{
	Pages->SetActiveWidgetIndex(Index);
}

void UIkkiMenuScreen::Host()
{
	if (APlayerController* Controller = Owner.Get())
	{
		Controller->GetGameInstance()->GetSubsystem<UIkkiOnlineSessions>()->HostGame();
	}
}

void UIkkiMenuScreen::OpenJoin()
{
	ShowPage(JoinPageIndex);
	JoinPage->Refresh();
}

void UIkkiMenuScreen::Solo()
{
	// Sans zone demandée : la ville.
	StartSolo(TEXT("solo"));
}

void UIkkiMenuScreen::TakeOff()
{
	// Décoller du hangar : directement en vol, dans la première zone.
	StartSolo(TEXT("solo?zone=0"));
}

void UIkkiMenuScreen::StartSolo(const FString& Options)
{
	if (APlayerController* Controller = Owner.Get())
	{
		UGameplayStatics::OpenLevel(Controller, FName(TEXT("/Engine/Maps/Entry")), true, Options);
	}
}

void UIkkiMenuScreen::OpenHangar()
{
	ShowShipPreview(true);
	ShowPage(HangarPage);
	// Le hangar reçoit les touches (I pour l'inventaire).
	FSlateApplication::Get().SetKeyboardFocus(StaticCastSharedPtr<SWidget>(HangarPageWidget));
}

void UIkkiMenuScreen::LeaveHangar()
{
	ShowShipPreview(false);
	ShowPage(MainPage);
}

void UIkkiMenuScreen::OpenShop(int32 ItemType)
{
	ShopPageWidget->ShowType(ItemType);
	ShowPage(ShopPage);
}

void UIkkiMenuScreen::ShowShipPreview(bool bShow)
{
	if (!bShow)
	{
		if (AIkkiShipPreview* Preview = ShipPreview.Get())
		{
			Preview->Destroy();
		}
		ShipPreview.Reset();
		return;
	}

	APlayerController* Controller = Owner.Get();
	if (ShipPreview.IsValid() || !Controller || !Controller->PlayerCameraManager)
	{
		return;
	}
	const FVector CameraLocation = Controller->PlayerCameraManager->GetCameraLocation();
	const FRotator CameraRotation = Controller->PlayerCameraManager->GetCameraRotation();
	const FVector Location = CameraLocation + CameraRotation.Vector() * PreviewDistance;
	ShipPreview = Controller->GetWorld()->SpawnActor<AIkkiShipPreview>(Location, FRotator(0.f, CameraRotation.Yaw + 150.f, 0.f));
}

void UIkkiMenuScreen::Quit()
{
	if (APlayerController* Controller = Owner.Get())
	{
		UKismetSystemLibrary::QuitGame(Controller, Controller, EQuitPreference::Quit, false);
	}
}
