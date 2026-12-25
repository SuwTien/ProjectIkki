// AIkkiPlayerController, suite : fenêtres ouvertes en jeu (avion, boutiques de la ville) et touche Échap.
#include "Core/IkkiPlayerController.h"

#include "Characters/IkkiPlaceMemory.h"
#include "Engine/GameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Network/IkkiWarpComponent.h"
#include "Town/IkkiInteractComponent.h"
#include "Town/IkkiShopStand.h"
#include "UI/IkkiGameWindow.h"
#include "UI/SIkkiAircraftWindow.h"
#include "UI/SIkkiPauseMenu.h"
#include "UI/Town/SIkkiShopWindow.h"
#include "World/IkkiZoneCatalog.h"

bool AIkkiPlayerController::IsWindowOpen() const
{
	return GameWindow && GameWindow->IsOpen();
}

void AIkkiPlayerController::CloseWindow()
{
	if (IsWindowOpen())
	{
		GameWindow->Close();
	}
}

void AIkkiPlayerController::OpenWindow(TFunctionRef<TSharedRef<SWidget>()> MakeContent)
{
	if (!GameWindow)
	{
		GameWindow = NewObject<UIkkiGameWindow>(this);
	}
	CloseWindow(); // Une seule fenêtre à la fois.
	GameWindow->Toggle(this, MakeContent);
}

void AIkkiPlayerController::ToggleAircraftTab(int32 Tab)
{
	const TSharedPtr<SIkkiAircraftWindow> Content = AircraftContent.Pin();
	if (IsWindowOpen() && Content.IsValid())
	{
		if (Content->WantsCloseFor(Tab))
		{
			CloseWindow();
		}
		else
		{
			Content->SelectTab(Tab);
		}
		return;
	}
	OpenWindow([this, Tab]() -> TSharedRef<SWidget>
	{
		const TSharedRef<SIkkiAircraftWindow> Window = SNew(SIkkiAircraftWindow).GameInstance(GetGameInstance()).Pawn(GetPawn()).InitialTab(Tab);
		AircraftContent = Window;
		return Window;
	});
}

void AIkkiPlayerController::OnInventory()
{
	ToggleAircraftTab(SIkkiAircraftWindow::TabEquipment);
}

void AIkkiPlayerController::OnSkillWindow()
{
	ToggleAircraftTab(SIkkiAircraftWindow::TabSkills);
}

void AIkkiPlayerController::OnInteract()
{
	if (IsWindowOpen())
	{
		CloseWindow();
	}
	else
	{
		OpenAimedShop();
	}
}

void AIkkiPlayerController::OpenAimedShop()
{
	const UIkkiInteractComponent* Interact = GetPawnComponent<UIkkiInteractComponent>();
	const AIkkiShopStand* Stand = Interact ? Interact->GetAimedShop() : nullptr;
	if (!Stand || IsWindowOpen())
	{
		return;
	}
	OpenWindow([this, Stand]() -> TSharedRef<SWidget>
	{
		const TSharedRef<SIkkiShopWindow> Window = SNew(SIkkiShopWindow).GameInstance(GetGameInstance()).Pawn(GetPawn()).Shop(&Stand->GetShop())
			.OnClose(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::CloseWindow));
		AircraftContent = Window->GetAircraftWindow();
		return Window;
	});
}

void AIkkiPlayerController::OnEscape()
{
	// Une fenêtre ouverte (le menu aussi) se ferme d'abord. Dans l'éditeur, Échap arrête déjà la partie.
	if (IsWindowOpen())
	{
		CloseWindow();
		return;
	}
	AircraftContent.Reset();
	OpenWindow([this]() -> TSharedRef<SWidget>
	{
		return SNew(SIkkiPauseMenu)
			.OnResume(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::CloseWindow))
			.OnHome(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::GoHome))
			.OnQuit(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::QuitGame));
	});
}

void AIkkiPlayerController::GoHome()
{
	RememberPlace();
	CloseWindow();
	Warp->RequestWarp(IkkiZones::Menu);
}

void AIkkiPlayerController::QuitGame()
{
	RememberPlace();
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AIkkiPlayerController::RememberPlace()
{
	GetGameInstance()->GetSubsystem<UIkkiPlaceMemory>()->Remember(this);
}
