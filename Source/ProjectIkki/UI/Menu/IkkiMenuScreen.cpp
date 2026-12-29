#include "UI/Menu/IkkiMenuScreen.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Characters/IkkiLookCatalog.h"
#include "Characters/IkkiPlaceMemory.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Network/IkkiOnlineSessions.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Menu/Home/SIkkiHomePage.h"
#include "UI/Menu/IkkiMenuStage.h"
#include "UI/Menu/SIkkiJoinPage.h"
#include "UI/Menu/Settings/SIkkiSettingsPage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "World/IkkiZoneCatalog.h"

namespace
{
	enum EPage : int32 { MainPage = 0, JoinPageIndex = 1, SettingsPage = 2 };
}

void UIkkiMenuScreen::Show(APlayerController* Controller)
{
	UGameViewportClient* Viewport = Controller && Controller->GetWorld() ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}
	Owner = Controller;
	Stage = NewObject<UIkkiMenuStage>(this);
	Stage->Open(Controller);
	UIkkiOnlineSessions* Sessions = Controller->GetGameInstance()->GetSubsystem<UIkkiOnlineSessions>();

	SAssignNew(Pages, SWidgetSwitcher)
	+ SWidgetSwitcher::Slot()
	[
		SAssignNew(HomePage, SIkkiHomePage)
		.Roster(Controller->GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>())
		.Looks(Controller->GetGameInstance()->GetSubsystem<UIkkiLookCatalog>())
		.OnShowLook(FIkkiOnLookPicked::CreateUObject(this, &UIkkiMenuScreen::ShowCharacter))
		.OnHost(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Host))
		.OnJoin(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenJoin))
		.OnSolo(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Solo))
		.OnSettings(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenSettings))
		.OnQuit(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Quit))
	]
	+ SWidgetSwitcher::Slot()
	[
		SAssignNew(JoinPage, SIkkiJoinPage)
		.Sessions(Sessions)
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenHome))
	]
	+ SWidgetSwitcher::Slot()
	[
		SNew(SIkkiSettingsPage)
		.OnBack(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenHome))
	];

	Root = SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(IkkiUiStyle::Background())
		[
			Pages.ToSharedRef()
		];

	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 10);

	Controller->SetInputMode(FInputModeUIOnly());
	Controller->bShowMouseCursor = true;
	OpenHome();
}

void UIkkiMenuScreen::Hide()
{
	APlayerController* Controller = Owner.Get();
	UGameViewportClient* Viewport = Controller && Controller->GetWorld() ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && Root.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	if (Stage)
	{
		Stage->Clear();
	}
	Root.Reset();
	HomePage.Reset();
	Pages.Reset();
	JoinPage.Reset();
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
	Stage->Clear();
	ShowPage(JoinPageIndex);
	JoinPage->Refresh();
}

void UIkkiMenuScreen::Solo()
{
	if (APlayerController* Controller = Owner.Get())
	{
		// Là où ce personnage a quitté, ou la ville la première fois.
		const int32 Zone = Controller->GetGameInstance()->GetSubsystem<UIkkiPlaceMemory>()->PrepareResume();
		UGameplayStatics::OpenLevel(Controller, FName(*IkkiZones::GetLevelPath(Zone)), true, FString::Printf(TEXT("solo?zone=%d"), Zone));
	}
}

void UIkkiMenuScreen::OpenHome()
{
	Stage->Clear();
	ShowPage(MainPage);
	HomePage->Open();
}

void UIkkiMenuScreen::OpenSettings()
{
	Stage->Clear();
	ShowPage(SettingsPage);
}

void UIkkiMenuScreen::ShowCharacter(FName LookId)
{
	if (LookId.IsNone())
	{
		Stage->Clear();
		return;
	}
	Stage->ShowCharacter(LookId);
}

void UIkkiMenuScreen::Quit()
{
	if (APlayerController* Controller = Owner.Get())
	{
		UKismetSystemLibrary::QuitGame(Controller, Controller, EQuitPreference::Quit, false);
	}
}
