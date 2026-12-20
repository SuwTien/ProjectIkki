#include "UI/Inventory/IkkiInventoryScreen.h"

#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Inventory/SIkkiInventoryWindow.h"

namespace
{
	void SetSteerSuspended(APlayerController* Controller, bool bSuspended)
	{
		const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		if (UIkkiFlightComponent* Flight = Pawn ? Pawn->FindComponentByClass<UIkkiFlightComponent>() : nullptr)
		{
			Flight->SetSteerSuspended(bSuspended);
		}
	}
}

void UIkkiInventoryScreen::Toggle(APlayerController* Controller)
{
	if (IsOpen())
	{
		Close();
	}
	else
	{
		Open(Controller);
	}
}

void UIkkiInventoryScreen::Open(APlayerController* Controller)
{
	UGameViewportClient* Viewport = Controller ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}
	Owner = Controller;
	Window = SNew(SIkkiInventoryWindow).Inventory(Controller->GetGameInstance()->GetSubsystem<UIkkiInventory>());
	Viewport->AddViewportWidgetContent(Window.ToSharedRef(), 20);

	// Les touches du jeu restent actives (I pour fermer), la souris sert à déplacer les objets.
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	Controller->SetInputMode(InputMode);
	Controller->bShowMouseCursor = true;
	SetSteerSuspended(Controller, true);
}

void UIkkiInventoryScreen::Close()
{
	APlayerController* Controller = Owner.Get();
	UGameViewportClient* Viewport = Controller ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && Window.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Window.ToSharedRef());
	}
	Window.Reset();
	if (Controller)
	{
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->bShowMouseCursor = false;
		SetSteerSuspended(Controller, false);
	}
}
