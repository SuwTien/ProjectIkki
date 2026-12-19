#include "Core/IkkiPlayerController.h"

#include "Core/IkkiInputSetup.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Flight/IkkiFlightComponent.h"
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
}

UIkkiFlightComponent* AIkkiPlayerController::GetFlight() const
{
	const APawn* ControlledPawn = GetPawn();
	return ControlledPawn ? ControlledPawn->FindComponentByClass<UIkkiFlightComponent>() : nullptr;
}

void AIkkiPlayerController::OnSteer(const FInputActionValue& Value)
{
	if (UIkkiFlightComponent* Flight = GetFlight())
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
	UIkkiFlightComponent* Flight = GetFlight();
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
