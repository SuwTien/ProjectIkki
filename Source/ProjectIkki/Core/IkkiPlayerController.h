#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "IkkiPlayerController.generated.h"

struct FInputActionValue;
class UIkkiFlightComponent;
class UIkkiStrafeComponent;
class UIkkiInputSetup;

/**
 * Reçoit les touches (Enhanced Input) et les transmet aux composants de l'avion possédé.
 * Ne contient aucune logique de jeu.
 */
class UIkkiMenuScreen;
class UIkkiWarpComponent;
class UIkkiGameWindow;
struct FInputActionInstance;
class SWidget;

UCLASS()
class PROJECTIKKI_API AIkkiPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AIkkiPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

private:
	/** Composant de l'avion possédé, ou nullptr. */
	template <class TComponent>
	TComponent* GetPawnComponent() const
	{
		const APawn* ControlledPawn = GetPawn();
		return ControlledPawn ? ControlledPawn->FindComponentByClass<TComponent>() : nullptr;
	}

	void OnSteer(const FInputActionValue& Value);
	void OnFastPressed();
	void OnFastReleased();
	void OnSlowPressed();
	void OnSlowReleased();
	void PushThrottle();

	void OnStrafeLeftPressed();
	void OnStrafeLeftReleased();
	void OnStrafeRightPressed();
	void OnStrafeRightReleased();
	void PushStrafe();
	void NotifySideTap(float Direction);

	void OnBoostPressed();
	void OnBoostReleased();

	void OnToggleHorizon();
	void OnRelevelPressed();
	void OnRelevelReleased();
	void SetLookBackHeld(bool bHeld);

	void OnZoom(const FInputActionValue& Value);
	void OnLock();
	void OnFirePressed();
	void OnFireReleased();
	void OnMissile();
	void OnQuit();
	void OnInventory();
	void OnSkillWindow();
	/** Touche 1 à 0 : la case de la barre qui correspond à l'action. */
	void OnSkillSlot(const FInputActionInstance& Instance);

	/** Ouvre une fenêtre (en fermant l'autre), ou la ferme. */
	void ToggleWindow(TObjectPtr<UIkkiGameWindow>& Window, TObjectPtr<UIkkiGameWindow>& Other, TFunctionRef<TSharedRef<SWidget>()> MakeContent);

	/** Fenêtre d'inventaire (touche I). */
	UPROPERTY()
	TObjectPtr<UIkkiGameWindow> InventoryWindow;

	/** Fenêtre des compétences (touche K). */
	UPROPERTY()
	TObjectPtr<UIkkiGameWindow> SkillWindow;

	/** Voyages par les portails. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiWarpComponent> Warp;

	/** Menu d'accueil, s'il est affiché (mode menu du Game Mode). */
	UPROPERTY()
	TObjectPtr<UIkkiMenuScreen> MenuScreen;

	/** Multiplicateur de la souris choisi dans le menu Réglages. */
	float MouseSensitivity = 1.f;

	UPROPERTY()
	TObjectPtr<UIkkiInputSetup> InputSetup;

	bool bFastHeld = false;
	bool bSlowHeld = false;
	bool bStrafeLeftHeld = false;
	bool bStrafeRightHeld = false;
};
