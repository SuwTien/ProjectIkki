#include "Core/IkkiPlayerController.h"

#include "Core/IkkiInputSetup.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"

void AIkkiPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController() || !InputSetup)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(InputSetup->Context, 0);
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AIkkiPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputSetup)
	{
		InputSetup = NewObject<UIkkiInputSetup>(this, TEXT("IkkiInputSetup"));
		InputSetup->Build();
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		return;
	}

	Input->BindAction(InputSetup->Steer, ETriggerEvent::Triggered, this, &AIkkiPlayerController::OnSteer);
	Input->BindAction(InputSetup->Fast, ETriggerEvent::Started, this, &AIkkiPlayerController::OnFastPressed);
	Input->BindAction(InputSetup->Fast, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnFastReleased);
	Input->BindAction(InputSetup->Slow, ETriggerEvent::Started, this, &AIkkiPlayerController::OnSlowPressed);
	Input->BindAction(InputSetup->Slow, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnSlowReleased);
	Input->BindAction(InputSetup->StrafeLeft, ETriggerEvent::Started, this, &AIkkiPlayerController::OnStrafeLeftPressed);
	Input->BindAction(InputSetup->StrafeLeft, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnStrafeLeftReleased);
	Input->BindAction(InputSetup->StrafeRight, ETriggerEvent::Started, this, &AIkkiPlayerController::OnStrafeRightPressed);
	Input->BindAction(InputSetup->StrafeRight, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnStrafeRightReleased);
	Input->BindAction(InputSetup->ToggleHorizon, ETriggerEvent::Started, this, &AIkkiPlayerController::OnToggleHorizon);
	Input->BindAction(InputSetup->Relevel, ETriggerEvent::Started, this, &AIkkiPlayerController::OnRelevelPressed);
	Input->BindAction(InputSetup->Relevel, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnRelevelReleased);
}

void AIkkiPlayerController::OnSteer(const FInputActionValue& Value)
{
	if (UIkkiFlightComponent* Flight = GetPawnComponent<UIkkiFlightComponent>())
	{
		Flight->AddSteerInput(Value.Get<FVector2D>());
	}
}

void AIkkiPlayerController::OnFastPressed()   { bFastHeld = true;  PushThrottle(); }
void AIkkiPlayerController::OnFastReleased()  { bFastHeld = false; PushThrottle(); }
void AIkkiPlayerController::OnSlowPressed()   { bSlowHeld = true;  PushThrottle(); }
void AIkkiPlayerController::OnSlowReleased()  { bSlowHeld = false; PushThrottle(); }

void AIkkiPlayerController::PushThrottle()
{
	UIkkiFlightComponent* Flight = GetPawnComponent<UIkkiFlightComponent>();
	if (!Flight)
	{
		return;
	}

	// Z et S en même temps s'annulent : vitesse normale.
	EIkkiThrottle Throttle = EIkkiThrottle::Normal;
	if (bFastHeld && !bSlowHeld)
	{
		Throttle = EIkkiThrottle::Fast;
	}
	else if (bSlowHeld && !bFastHeld)
	{
		Throttle = EIkkiThrottle::Slow;
	}
	Flight->SetThrottle(Throttle);
}

void AIkkiPlayerController::OnStrafeLeftPressed()   { bStrafeLeftHeld = true;   PushStrafe(); }
void AIkkiPlayerController::OnStrafeLeftReleased()  { bStrafeLeftHeld = false;  PushStrafe(); }
void AIkkiPlayerController::OnStrafeRightPressed()  { bStrafeRightHeld = true;  PushStrafe(); }
void AIkkiPlayerController::OnStrafeRightReleased() { bStrafeRightHeld = false; PushStrafe(); }

void AIkkiPlayerController::PushStrafe()
{
	if (UIkkiStrafeComponent* Strafe = GetPawnComponent<UIkkiStrafeComponent>())
	{
		// Q et D en même temps s'annulent.
		Strafe->SetStrafeInput((bStrafeRightHeld ? 1.f : 0.f) - (bStrafeLeftHeld ? 1.f : 0.f));
	}
}

void AIkkiPlayerController::OnToggleHorizon()
{
	if (UIkkiHorizonComponent* Horizon = GetPawnComponent<UIkkiHorizonComponent>())
	{
		Horizon->ToggleMode();
	}
}

void AIkkiPlayerController::OnRelevelPressed()
{
	if (UIkkiHorizonComponent* Horizon = GetPawnComponent<UIkkiHorizonComponent>())
	{
		Horizon->SetRelevelHeld(true);
	}
}

void AIkkiPlayerController::OnRelevelReleased()
{
	if (UIkkiHorizonComponent* Horizon = GetPawnComponent<UIkkiHorizonComponent>())
	{
		Horizon->SetRelevelHeld(false);
	}
}
