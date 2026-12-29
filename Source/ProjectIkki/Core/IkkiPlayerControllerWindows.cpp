// AIkkiPlayerController, suite : fenêtres ouvertes en jeu (avion, boutiques de la ville) et touche Échap.
#include "Core/IkkiPlayerController.h"

#include "Characters/IkkiPlaceMemory.h"
#include "Engine/GameInstance.h"
#include "Flight/IkkiLandingComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Network/IkkiWarpComponent.h"
#include "Inventory/IkkiInventory.h"
#include "Skills/IkkiSkillTargetingComponent.h"
#include "Supply/IkkiAircraftCondition.h"
#include "Town/IkkiInteractComponent.h"
#include "Town/IkkiShopCatalog.h"
#include "Town/IkkiShopStand.h"
#include "Town/IkkiWalkComponent.h"
#include "UI/Formation/SIkkiFormationWindow.h"
#include "UI/IkkiGameWindow.h"
#include "UI/Kit/SIkkiConfirm.h"
#include "UI/SIkkiAircraftWindow.h"
#include "UI/SIkkiPauseMenu.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "UI/Town/SIkkiShopWindow.h"
#include "UI/Town/SIkkiSupplyPage.h"
#include "World/IkkiZoneCatalog.h"

namespace
{
	/** Durée du passage entre la vue du personnage et celle de la boutique, en secondes. */
	constexpr float ShopViewBlendTime = 0.25f;
}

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
	// Rend la vue au personnage après une boutique.
	if (GetPawn() && Cast<AIkkiShopStand>(GetViewTarget()))
	{
		SetViewTargetWithBlend(GetPawn(), ShopViewBlendTime);
	}
	if (PendingAnswer)
	{
		AnswerQuestion(false);
	}
}

void AIkkiPlayerController::OpenQuestion(const FText& Title, const FText& Message, TFunction<void(bool)> OnAnswer)
{
	OpenWindow([&]() -> TSharedRef<SWidget>
	{
		return SNew(SIkkiConfirm)
			.Title(Title)
			.Message(Message)
			.ConfirmText(FText::FromString(TEXT("Oui")))
			.CancelText(FText::FromString(TEXT("Non")))
			.OnConfirm(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::AnswerQuestion, true))
			.OnCancel(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::AnswerQuestion, false));
	});
	AircraftContent.Reset();
	PendingAnswer = MoveTemp(OnAnswer);
}

void AIkkiPlayerController::AnswerQuestion(bool bAccepted)
{
	// Vidée d'abord : fermer la fenêtre ne doit pas répondre une deuxième fois.
	const TFunction<void(bool)> Answer = MoveTemp(PendingAnswer);
	PendingAnswer = nullptr;
	CloseWindow();
	if (Answer)
	{
		Answer(bAccepted);
	}
}

void AIkkiPlayerController::CancelQuestion()
{
	if (PendingAnswer)
	{
		PendingAnswer = nullptr;
		CloseWindow();
	}
}

void AIkkiPlayerController::OpenWindow(TFunctionRef<TSharedRef<SWidget>()> MakeContent)
{
	if (!GameWindow)
	{
		GameWindow = NewObject<UIkkiGameWindow>(this);
	}
	SkillTargeting->Cancel();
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

void AIkkiPlayerController::OnFormation()
{
	if (IsWindowOpen() && FormationContent.IsValid())
	{
		CloseWindow();
		return;
	}
	AircraftContent.Reset();
	OpenWindow([this]() -> TSharedRef<SWidget>
	{
		const TSharedRef<SIkkiFormationWindow> Window = SNew(SIkkiFormationWindow).Formation(Formation);
		FormationContent = Window;
		return Window;
	});
}

void AIkkiPlayerController::OnInteract()
{
	if (IsWindowOpen())
	{
		CloseWindow();
	}
	else if (UIkkiLandingComponent::IsOnPad(GetPawn()))
	{
		OpenSupplyWindow();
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
	if (Stand->IsInWall())
	{
		SetViewTargetWithBlend(const_cast<AIkkiShopStand*>(Stand), ShopViewBlendTime);
	}
}

void AIkkiPlayerController::OfferSupplies()
{
	if (!GetPawn() || IsWindowOpen())
	{
		return; // Pas encore là, ou occupé (vote du groupe) : on réessaie.
	}
	GetWorldTimerManager().ClearTimer(ArrivalTimer);
	if (!GetPawnComponent<UIkkiWalkComponent>() || !GetGameInstance()->GetSubsystem<UIkkiAircraftCondition>()->NeedsSupply())
	{
		return;
	}
	OpenSupplyWindow();
}

void AIkkiPlayerController::OnLand()
{
	UIkkiLandingComponent* Landing = GetPawnComponent<UIkkiLandingComponent>();
	if (!Landing || HasQuestion())
	{
		return;
	}
	if (Landing->IsActive())
	{
		CloseWindow(); // On décolle : plus de rachat ni de changement de pièces.
	}
	Landing->OnLandedOnPad.BindUObject(this, &AIkkiPlayerController::OfferPadSupplies);
	Landing->Toggle();
}

void AIkkiPlayerController::OfferPadSupplies()
{
	if (!IsWindowOpen() && GetGameInstance()->GetSubsystem<UIkkiAircraftCondition>()->NeedsSupply())
	{
		OpenSupplyWindow();
	}
}

void AIkkiPlayerController::OpenSupplyWindow()
{
	const FIkkiTownShop* Shop = IkkiShops::GetAll().FindByPredicate([](const FIkkiTownShop& Other) { return Other.Kind == EIkkiShopKind::Supply; });
	AircraftContent.Reset();
	OpenWindow([this, Shop]() -> TSharedRef<SWidget>
	{
		return SNew(SIkkiShopFrame).Shop(Shop).Inventory(GetGameInstance()->GetSubsystem<UIkkiInventory>()).Centered(true)
			.OnClose(FSimpleDelegate::CreateUObject(this, &AIkkiPlayerController::CloseWindow))
			[
				SNew(SIkkiSupplyPage).GameInstance(GetGameInstance())
			];
	});
}

void AIkkiPlayerController::OnEscape()
{
	if (SkillTargeting->IsChoosing())
	{
		SkillTargeting->Cancel();
		return;
	}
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
