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
 * Reçoit les touches (Enhanced Input) et les transmet aux composants de l'avion (ou du personnage, en ville) possédé.
 * Ne contient aucune logique de jeu. Les fenêtres ouvertes en jeu sont dans IkkiPlayerControllerWindows.cpp.
 */
class UIkkiMenuScreen;
class UIkkiWarpComponent;
class UIkkiFormationComponent;
class UIkkiSkillTargetingComponent;
class UIkkiGameWindow;
class SIkkiAircraftWindow;
class SIkkiFormationWindow;
struct FInputActionInstance;
class SWidget;

UCLASS()
class PROJECTIKKI_API AIkkiPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AIkkiPlayerController();

	virtual void PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel) override;

	/** Pop-up oui / non pendant le jeu. La fermer autrement (Échap, autre fenêtre) vaut un non. */
	void OpenQuestion(const FText& Title, const FText& Message, TFunction<void(bool)> OnAnswer);

	/** Une question attend sa réponse. */
	bool HasQuestion() const { return static_cast<bool>(PendingAnswer); }

	/** Ferme la question sans répondre (elle n'a plus lieu d'être). */
	void CancelQuestion();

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
	/** En ville : Z, S, Q, D font marcher le personnage. */
	void PushWalk();

	void OnStrafeLeftPressed();
	void OnStrafeLeftReleased();
	void OnStrafeRightPressed();
	void OnStrafeRightReleased();
	void PushStrafe();
	void NotifySideTap(float Direction);

	void OnBoostPressed();
	void OnBoostReleased();

	/** C : se poser ou décoller. */
	void OnLand();
	void OnToggleHorizon();
	void OnRelevelPressed();
	void OnRelevelReleased();
	void SetLookBackHeld(bool bHeld);

	void OnZoom(const FInputActionValue& Value);
	void OnLock();
	void OnLockReleased();
	void OnFirePressed();
	void OnFireReleased();
	void OnMissile();
	/** Échap : ferme la fenêtre ouverte, sinon ouvre le menu (Reprendre, Accueil, Quitter le jeu). */
	void OnEscape();
	void GoHome();
	void QuitGame();

	/** Note où l'on est, pour y revenir la prochaine fois (UIkkiPlaceMemory). */
	void RememberPlace();
	FTimerHandle RememberTimer;

	void OnInventory();
	void OnSkillWindow();
	void OnFormation();
	void OnFormationFlight();
	/** E : ouvre la boutique visée (ou le rachat, posé sur un pad), ou ferme la fenêtre ouverte. */
	void OnInteract();
	/** Touche 1 à 0 : la case de la barre qui correspond à l'action. */
	void OnSkillSlot(const FInputActionInstance& Instance);

	/** Ouvre la fenêtre de l'avion sur cet onglet, passe à cet onglet, ou ferme si c'est déjà lui. */
	void ToggleAircraftTab(int32 Tab);

	/** En ville : ouvre la boutique devant laquelle le personnage regarde, s'il y en a une à portée. */
	void OpenAimedShop();

	/** Fenêtres de jeu : une seule ouverte à la fois. */
	bool IsWindowOpen() const;
	void OpenWindow(TFunctionRef<TSharedRef<SWidget>()> MakeContent);
	void CloseWindow();
	void AnswerQuestion(bool bAccepted);

	/** À l'arrivée en ville : propose de ravitailler l'avion s'il lui manque quelque chose. */
	void OfferSupplies();
	/** Posé sur un pad : la même fenêtre qu'en ville, s'il manque quelque chose. */
	void OfferPadSupplies();
	void OpenSupplyWindow();
	FTimerHandle ArrivalTimer;

	/** Réponse attendue par la question ouverte (vide sinon). */
	TFunction<void(bool)> PendingAnswer;

	/** La fenêtre ouverte en jeu : avion (I : équipement, K : compétences) ou boutique de la ville. */
	UPROPERTY()
	TObjectPtr<UIkkiGameWindow> GameWindow;

	/** Fenêtre de l'avion affichée dedans (nul sinon), pour changer d'onglet sans la refaire. */
	TWeakPtr<SIkkiAircraftWindow> AircraftContent;

	/** Fenêtre Formation affichée (nul sinon) : la même touche la ferme. */
	TWeakPtr<SIkkiFormationWindow> FormationContent;

	/** Créer, rejoindre, inviter : demandes de formation. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiFormationComponent> Formation;

	/** Choix de la cible d'une compétence. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiSkillTargetingComponent> SkillTargeting;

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
