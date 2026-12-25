#include "UI/IkkiGameWindow.h"

#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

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

void UIkkiGameWindow::Toggle(APlayerController* Controller, TFunctionRef<TSharedRef<SWidget>()> MakeContent)
{
	if (IsOpen())
	{
		Close();
	}
	else
	{
		Open(Controller, MakeContent);
	}
}

void UIkkiGameWindow::Open(APlayerController* Controller, TFunctionRef<TSharedRef<SWidget>()> MakeContent)
{
	UGameViewportClient* Viewport = Controller ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}
	Owner = Controller;
	Window = MakeContent();
	Viewport->AddViewportWidgetContent(Window.ToSharedRef(), 20);

	// Les touches du jeu restent actives (la même touche ferme), la souris sert à glisser les objets.
	FreeMouse(Controller, true);
}

void UIkkiGameWindow::FreeMouse(APlayerController* Controller, bool bFree)
{
	if (!Controller)
	{
		return;
	}
	if (bFree)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		Controller->SetInputMode(InputMode);
	}
	else
	{
		Controller->SetInputMode(FInputModeGameOnly());
	}
	Controller->bShowMouseCursor = bFree;
	SetSteerSuspended(Controller, bFree);
}

void UIkkiGameWindow::Close()
{
	APlayerController* Controller = Owner.Get();
	UGameViewportClient* Viewport = Controller ? Controller->GetWorld()->GetGameViewport() : nullptr;
	if (Viewport && Window.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Window.ToSharedRef());
	}
	Window.Reset();
	FreeMouse(Controller, false);
}
