#include "Core/IkkiPlayerController.h"

#include "Camera/IkkiCameraComponent.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Core/IkkiGameMode.h"
#include "Core/IkkiInputSetup.h"
#include "Core/IkkiUserSettings.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Network/IkkiWarpComponent.h"
#include "Town/IkkiWalkComponent.h"
#include "UI/IkkiGameWindow.h"
#include "UI/SIkkiAircraftWindow.h"
#include "Inventory/IkkiInventory.h"
#include "Skills/IkkiSkillComponent.h"
#include "UI/Menu/IkkiMenuScreen.h"

AIkkiPlayerController::AIkkiPlayerController()
{
	Warp = CreateDefaultSubobject<UIkkiWarpComponent>(TEXT("Warp"));
}

void AIkkiPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController() || !InputSetup)
	{
		return;
	}

	MouseSensitivity = UIkkiUserSettings::Load()->MouseSensitivity;

	// Menu d'accueil : vue sur le terrain depuis le ciel, souris libre pour cliquer.
	const AIkkiGameMode* GameMode = GetWorld()->GetAuthGameMode<AIkkiGameMode>();
	if (GameMode && GameMode->IsMenuMode())
	{
		SetInitialLocationAndRotation(FVector(-60000.f, -20000.f, 30000.f), FRotator(-12.f, 15.f, 0.f));
		MenuScreen = NewObject<UIkkiMenuScreen>(this);
		MenuScreen->Show(this);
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

void AIkkiPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MenuScreen)
	{
		MenuScreen->Hide();
	}
	if (AircraftWindow)
	{
		AircraftWindow->Close();
	}
	Super::EndPlay(EndPlayReason);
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
	Input->BindAction(InputSetup->Boost, ETriggerEvent::Started, this, &AIkkiPlayerController::OnBoostPressed);
	Input->BindAction(InputSetup->Boost, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnBoostReleased);
	Input->BindAction(InputSetup->ToggleHorizon, ETriggerEvent::Started, this, &AIkkiPlayerController::OnToggleHorizon);
	Input->BindAction(InputSetup->Relevel, ETriggerEvent::Started, this, &AIkkiPlayerController::OnRelevelPressed);
	Input->BindAction(InputSetup->Relevel, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnRelevelReleased);
	Input->BindAction(InputSetup->Zoom, ETriggerEvent::Triggered, this, &AIkkiPlayerController::OnZoom);
	Input->BindAction(InputSetup->Lock, ETriggerEvent::Started, this, &AIkkiPlayerController::OnLock);
	Input->BindAction(InputSetup->Fire, ETriggerEvent::Started, this, &AIkkiPlayerController::OnFirePressed);
	Input->BindAction(InputSetup->Fire, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnFireReleased);
	// Clic droit gardé enfoncé : un missile à chaque fin de recharge (Triggered revient à chaque image).
	Input->BindAction(InputSetup->Missile, ETriggerEvent::Triggered, this, &AIkkiPlayerController::OnMissile);
	Input->BindAction(InputSetup->Quit, ETriggerEvent::Started, this, &AIkkiPlayerController::OnQuit);
	Input->BindAction(InputSetup->Inventory, ETriggerEvent::Started, this, &AIkkiPlayerController::OnInventory);
	Input->BindAction(InputSetup->SkillWindow, ETriggerEvent::Started, this, &AIkkiPlayerController::OnSkillWindow);
	for (const UInputAction* SkillAction : InputSetup->SkillSlots)
	{
		Input->BindAction(SkillAction, ETriggerEvent::Started, this, &AIkkiPlayerController::OnSkillSlot);
	}
}

void AIkkiPlayerController::OnSteer(const FInputActionValue& Value)
{
	// En ville : la souris tourne la caméra, sauf quand elle sert dans une fenêtre.
	if (UIkkiWalkComponent* Walk = GetPawnComponent<UIkkiWalkComponent>())
	{
		if (!AircraftWindow || !AircraftWindow->IsOpen())
		{
			Walk->AddLookInput(Value.Get<FVector2D>() * MouseSensitivity);
		}
		return;
	}

	// Vue arrière : la souris tourne la caméra au lieu de diriger l'avion.
	UIkkiCameraComponent* CameraControl = GetPawnComponent<UIkkiCameraComponent>();
	if (CameraControl && CameraControl->IsLookBackHeld())
	{
		CameraControl->AddOrbitInput(Value.Get<FVector2D>());
		return;
	}

	if (UIkkiFlightComponent* Flight = GetPawnComponent<UIkkiFlightComponent>())
	{
		Flight->AddSteerInput(Value.Get<FVector2D>() * MouseSensitivity);
	}
}

void AIkkiPlayerController::OnFastPressed()   { bFastHeld = true;  PushThrottle(); }
void AIkkiPlayerController::OnFastReleased()  { bFastHeld = false; PushThrottle(); }
void AIkkiPlayerController::OnSlowPressed()   { bSlowHeld = true;  PushThrottle(); }
void AIkkiPlayerController::OnSlowReleased()  { bSlowHeld = false; PushThrottle(); }

void AIkkiPlayerController::PushWalk()
{
	if (UIkkiWalkComponent* Walk = GetPawnComponent<UIkkiWalkComponent>())
	{
		// Deux touches opposées s'annulent.
		Walk->SetMoveInput(FVector2D((bFastHeld ? 1.f : 0.f) - (bSlowHeld ? 1.f : 0.f),
			(bStrafeRightHeld ? 1.f : 0.f) - (bStrafeLeftHeld ? 1.f : 0.f)));
	}
}

void AIkkiPlayerController::PushThrottle()
{
	PushWalk();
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

void AIkkiPlayerController::OnStrafeLeftPressed()   { bStrafeLeftHeld = true;   PushStrafe(); NotifySideTap(-1.f); }
void AIkkiPlayerController::OnStrafeLeftReleased()  { bStrafeLeftHeld = false;  PushStrafe(); }
void AIkkiPlayerController::OnStrafeRightPressed()  { bStrafeRightHeld = true;  PushStrafe(); NotifySideTap(1.f); }
void AIkkiPlayerController::OnStrafeRightReleased() { bStrafeRightHeld = false; PushStrafe(); }

void AIkkiPlayerController::PushStrafe()
{
	PushWalk();
	if (UIkkiStrafeComponent* Strafe = GetPawnComponent<UIkkiStrafeComponent>())
	{
		// Q et D en même temps s'annulent.
		Strafe->SetStrafeInput((bStrafeRightHeld ? 1.f : 0.f) - (bStrafeLeftHeld ? 1.f : 0.f));
	}
}

void AIkkiPlayerController::NotifySideTap(float Direction)
{
	if (UIkkiRollComponent* Roll = GetPawnComponent<UIkkiRollComponent>())
	{
		Roll->NotifySideTap(Direction);
	}
}

void AIkkiPlayerController::OnBoostPressed()
{
	if (UIkkiBoostComponent* Boost = GetPawnComponent<UIkkiBoostComponent>())
	{
		Boost->SetBoostHeld(true);
	}
}

void AIkkiPlayerController::OnBoostReleased()
{
	if (UIkkiBoostComponent* Boost = GetPawnComponent<UIkkiBoostComponent>())
	{
		Boost->SetBoostHeld(false);
	}
}

void AIkkiPlayerController::OnToggleHorizon()
{
	if (UIkkiHorizonComponent* Horizon = GetPawnComponent<UIkkiHorizonComponent>())
	{
		Horizon->ToggleMode();
	}
}

void AIkkiPlayerController::OnRelevelPressed()  { SetLookBackHeld(true); }
void AIkkiPlayerController::OnRelevelReleased() { SetLookBackHeld(false); }

void AIkkiPlayerController::SetLookBackHeld(bool bHeld)
{
	// R : un seul geste, comme dans le jeu de référence : vue arrière, caméra à la souris,
	// avion tout droit, et remise à plat en mode libre.
	if (UIkkiHorizonComponent* Horizon = GetPawnComponent<UIkkiHorizonComponent>())
	{
		Horizon->SetRelevelHeld(bHeld);
	}
	if (UIkkiCameraComponent* CameraControl = GetPawnComponent<UIkkiCameraComponent>())
	{
		CameraControl->SetLookBackHeld(bHeld);
	}
	if (UIkkiFlightComponent* Flight = GetPawnComponent<UIkkiFlightComponent>())
	{
		Flight->SetSteerSuspended(bHeld);
	}
}

void AIkkiPlayerController::OnZoom(const FInputActionValue& Value)
{
	if (UIkkiCameraComponent* CameraControl = GetPawnComponent<UIkkiCameraComponent>())
	{
		CameraControl->AddZoomInput(Value.Get<float>());
	}
}

void AIkkiPlayerController::OnLock()
{
	if (UIkkiAimComponent* Aim = GetPawnComponent<UIkkiAimComponent>())
	{
		Aim->ToggleLock();
	}
}

void AIkkiPlayerController::OnFirePressed()
{
	if (UIkkiCannonComponent* Cannon = GetPawnComponent<UIkkiCannonComponent>())
	{
		Cannon->SetTriggerHeld(true);
	}
}

void AIkkiPlayerController::OnFireReleased()
{
	if (UIkkiCannonComponent* Cannon = GetPawnComponent<UIkkiCannonComponent>())
	{
		Cannon->SetTriggerHeld(false);
	}
}

void AIkkiPlayerController::OnMissile()
{
	if (UIkkiMissileLauncherComponent* Launcher = GetPawnComponent<UIkkiMissileLauncherComponent>())
	{
		Launcher->Fire();
	}
}

void AIkkiPlayerController::ToggleAircraftTab(int32 Tab)
{
	if (!AircraftWindow)
	{
		AircraftWindow = NewObject<UIkkiGameWindow>(this);
	}
	const TSharedPtr<SIkkiAircraftWindow> Content = AircraftContent.Pin();
	if (AircraftWindow->IsOpen() && Content.IsValid() && !Content->WantsCloseFor(Tab))
	{
		Content->SelectTab(Tab);
		return;
	}
	AircraftWindow->Toggle(this, [this, Tab]() -> TSharedRef<SWidget>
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

void AIkkiPlayerController::OnSkillSlot(const FInputActionInstance& Instance)
{
	UIkkiSkillComponent* SkillUser = GetPawnComponent<UIkkiSkillComponent>();
	if (!InputSetup || !SkillUser)
	{
		return;
	}
	for (int32 Index = 0; Index < InputSetup->SkillSlots.Num(); ++Index)
	{
		if (InputSetup->SkillSlots[Index].Get() == Instance.GetSourceAction())
		{
			SkillUser->UseSlot(Index);
			return;
		}
	}
}

void AIkkiPlayerController::OnQuit()
{
	// Dans l'éditeur, Échap arrête déjà la partie ; dans le jeu empaqueté, il quitte.
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
