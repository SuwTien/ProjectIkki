#include "Core/IkkiPlayerController.h"

#include "Camera/IkkiCameraComponent.h"
#include "Characters/IkkiCharacterRoster.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiGameMode.h"
#include "Core/IkkiInputSetup.h"
#include "Core/IkkiUserSettings.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "Formation/IkkiFormationComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "TimerManager.h"
#include "Network/IkkiWarpComponent.h"
#include "Town/IkkiWalkComponent.h"
#include "UI/IkkiGameWindow.h"
#include "UI/IkkiHUD.h"
#include "Inventory/IkkiInventory.h"
#include "Skills/IkkiSkillTargetingComponent.h"
#include "UI/Menu/IkkiMenuScreen.h"

namespace
{
	/** Place du joueur notée aussi de temps en temps (coupure, plantage), en s. */
	constexpr float RememberPlaceInterval = 10.f;
	/** Attente du personnage à l'arrivée sur une map (en ligne, il vient du serveur), en s. */
	constexpr float ArrivalCheckInterval = 0.2f;
}

AIkkiPlayerController::AIkkiPlayerController()
{
	Warp = CreateDefaultSubobject<UIkkiWarpComponent>(TEXT("Warp"));
	Formation = CreateDefaultSubobject<UIkkiFormationComponent>(TEXT("Formation"));
	SkillTargeting = CreateDefaultSubobject<UIkkiSkillTargetingComponent>(TEXT("SkillTargeting"));
}

void AIkkiPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController() || !InputSetup)
	{
		return;
	}

	MouseSensitivity = UIkkiUserSettings::Load()->MouseSensitivity;

	// Menu d'accueil (il pose sa propre caméra).
	const AIkkiGameMode* GameMode = GetWorld()->GetAuthGameMode<AIkkiGameMode>();
	if (GameMode && GameMode->IsMenuMode())
	{
		MenuScreen = NewObject<UIkkiMenuScreen>(this);
		MenuScreen->Show(this);
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		// Voyage en groupe : le joueur garde son sous-système mais change de contrôleur, on retire les touches de l'ancien.
		Subsystem->ClearAllMappings();
		Subsystem->AddMappingContext(InputSetup->Context, 0);
	}

	// Le joueur porte le nom de son personnage, partout (au-dessus de lui, formation, votes), au lieu de son nom Steam.
	if (const FIkkiCharacter* ActiveCharacter = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->GetActive())
	{
		SetName(ActiveCharacter->Name);
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	GetWorldTimerManager().SetTimer(RememberTimer, this, &AIkkiPlayerController::RememberPlace, RememberPlaceInterval, true);
	GetWorldTimerManager().SetTimer(ArrivalTimer, this, &AIkkiPlayerController::OfferSupplies, ArrivalCheckInterval, true);
}

void AIkkiPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Fenêtre fermée ou Alt+F4. Pas en changeant de map : on serait noté dans le portail.
	const bool bClosing = EndPlayReason == EEndPlayReason::Quit || EndPlayReason == EEndPlayReason::EndPlayInEditor;
	if (bClosing && IsLocalController() && !MenuScreen)
	{
		RememberPlace();
	}
	if (MenuScreen)
	{
		MenuScreen->Hide();
	}
	CancelQuestion();
	CloseWindow();
	Super::EndPlay(EndPlayReason);
}

void AIkkiPlayerController::PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel)
{
	Super::PreClientTravel(PendingURL, TravelType, bIsSeamlessTravel);
	CancelQuestion();
	CloseWindow();
	Warp->NotifyGroupTravel(PendingURL);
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
	Input->BindAction(InputSetup->Land, ETriggerEvent::Started, this, &AIkkiPlayerController::OnLand);
	Input->BindAction(InputSetup->ToggleHorizon, ETriggerEvent::Started, this, &AIkkiPlayerController::OnToggleHorizon);
	Input->BindAction(InputSetup->Relevel, ETriggerEvent::Started, this, &AIkkiPlayerController::OnRelevelPressed);
	Input->BindAction(InputSetup->Relevel, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnRelevelReleased);
	Input->BindAction(InputSetup->Zoom, ETriggerEvent::Triggered, this, &AIkkiPlayerController::OnZoom);
	Input->BindAction(InputSetup->Lock, ETriggerEvent::Started, this, &AIkkiPlayerController::OnLock);
	Input->BindAction(InputSetup->Lock, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnLockReleased);
	Input->BindAction(InputSetup->Fire, ETriggerEvent::Started, this, &AIkkiPlayerController::OnFirePressed);
	Input->BindAction(InputSetup->Fire, ETriggerEvent::Completed, this, &AIkkiPlayerController::OnFireReleased);
	// Clic droit gardé enfoncé : un missile à chaque fin de recharge (Triggered revient à chaque image).
	Input->BindAction(InputSetup->Missile, ETriggerEvent::Triggered, this, &AIkkiPlayerController::OnMissile);
	Input->BindAction(InputSetup->Menu, ETriggerEvent::Started, this, &AIkkiPlayerController::OnEscape);
	Input->BindAction(InputSetup->Inventory, ETriggerEvent::Started, this, &AIkkiPlayerController::OnInventory);
	Input->BindAction(InputSetup->SkillWindow, ETriggerEvent::Started, this, &AIkkiPlayerController::OnSkillWindow);
	Input->BindAction(InputSetup->Formation, ETriggerEvent::Started, this, &AIkkiPlayerController::OnFormation);
	Input->BindAction(InputSetup->FormationFlight, ETriggerEvent::Started, this, &AIkkiPlayerController::OnFormationFlight);
	Input->BindAction(InputSetup->Interact, ETriggerEvent::Started, this, &AIkkiPlayerController::OnInteract);
	Input->BindAction(InputSetup->SelfCast, ETriggerEvent::Started, SkillTargeting.Get(), &UIkkiSkillTargetingComponent::ConfirmSelf);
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
		if (!IsWindowOpen())
		{
			Walk->AddLookInput(Value.Get<FVector2D>() * MouseSensitivity);
		}
		return;
	}

	UIkkiTurretComponent* Turret = GetPawnComponent<UIkkiTurretComponent>();
	UIkkiCameraComponent* CameraControl = GetPawnComponent<UIkkiCameraComponent>();
	UIkkiLandingComponent* Landing = GetPawnComponent<UIkkiLandingComponent>();
	const AIkkiHUD* Hud = GetHUD<AIkkiHUD>();
	const FVector2D CursorLimit = Hud ? Hud->GetPointerLimit() : FVector2D::UnitVector;

	// Choix d'une cible alors que la souris sert à autre chose qu'à piloter : elle ne mène que le pointeur.
	if (SkillTargeting->HasOwnPointer())
	{
		SkillTargeting->MovePointer(Value.Get<FVector2D>() * MouseSensitivity, CursorLimit);
		return;
	}

	// Mode tourelle : la souris vise, R maintenu ou non.
	if (Turret && Turret->IsDeployed())
	{
		if (!IsWindowOpen())
		{
			Turret->AddAimInput(Value.Get<FVector2D>() * MouseSensitivity);
		}
		return;
	}

	// Vue arrière : la souris tourne la caméra au lieu de diriger l'avion.
	if (CameraControl && CameraControl->IsLookBackHeld())
	{
		CameraControl->AddOrbitInput(Value.Get<FVector2D>());
		return;
	}

	// Posé, ou en train de se poser : la souris tourne le Tank, ou la vue des autres.
	if (Landing && Landing->IsActive())
	{
		if (!IsWindowOpen())
		{
			Landing->AddLookInput(Value.Get<FVector2D>() * MouseSensitivity);
		}
		return;
	}

	if (UIkkiFlightComponent* Flight = GetPawnComponent<UIkkiFlightComponent>())
	{
		Flight->AddSteerInput(Value.Get<FVector2D>() * MouseSensitivity, CursorLimit);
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
	// La même touche fait courir, en ville.
	if (UIkkiWalkComponent* Walk = GetPawnComponent<UIkkiWalkComponent>())
	{
		Walk->SetRunning(true);
	}
	if (UIkkiAimComponent* Aim = GetPawnComponent<UIkkiAimComponent>())
	{
		Aim->ToggleLock();
	}
}

void AIkkiPlayerController::OnLockReleased()
{
	if (UIkkiWalkComponent* Walk = GetPawnComponent<UIkkiWalkComponent>())
	{
		Walk->SetRunning(false);
	}
}

void AIkkiPlayerController::OnFirePressed()
{
	if (SkillTargeting->IsChoosing())
	{
		SkillTargeting->ConfirmAtPointer();
		return;
	}
	OpenAimedShop(); // En ville seulement : l'avion n'a pas de boutique devant lui.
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

void AIkkiPlayerController::OnFormationFlight()
{
	if (UIkkiFormationFlightComponent* FormationFlight = GetPawnComponent<UIkkiFormationFlightComponent>())
	{
		FormationFlight->Toggle();
	}
}

void AIkkiPlayerController::OnSkillSlot(const FInputActionInstance& Instance)
{
	if (!InputSetup)
	{
		return;
	}
	for (int32 Index = 0; Index < InputSetup->SkillSlots.Num(); ++Index)
	{
		if (InputSetup->SkillSlots[Index].Get() == Instance.GetSourceAction())
		{
			SkillTargeting->PressSlot(Index, !IsWindowOpen());
			return;
		}
	}
}
