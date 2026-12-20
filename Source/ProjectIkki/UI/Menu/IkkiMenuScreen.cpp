#include "UI/Menu/IkkiMenuScreen.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Network/IkkiOnlineSessions.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Menu/SIkkiJoinPage.h"
#include "UI/Menu/SIkkiMainPage.h"
#include "UI/Menu/Settings/SIkkiSettingsPage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SWidgetSwitcher.h"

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
	UIkkiOnlineSessions* Sessions = Controller->GetGameInstance()->GetSubsystem<UIkkiOnlineSessions>();

	SAssignNew(Pages, SWidgetSwitcher)
	+ SWidgetSwitcher::Slot()
	[
		SNew(SIkkiMainPage)
		.OnHost(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Host))
		.OnJoin(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::OpenJoin))
		.OnSolo(FSimpleDelegate::CreateUObject(this, &UIkkiMenuScreen::Solo))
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
	Root.Reset();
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
	ShowPage(JoinPageIndex);
	JoinPage->Refresh();
}

void UIkkiMenuScreen::Solo()
{
	if (APlayerController* Controller = Owner.Get())
	{
		UGameplayStatics::OpenLevel(Controller, FName(TEXT("/Engine/Maps/Entry")), true, TEXT("solo"));
	}
}

void UIkkiMenuScreen::Quit()
{
	if (APlayerController* Controller = Owner.Get())
	{
		UKismetSystemLibrary::QuitGame(Controller, Controller, EQuitPreference::Quit, false);
	}
}
