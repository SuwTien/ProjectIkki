#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiLandingSettings.h"
#include "Flight/IkkiGroundDrive.h"
#include "Flight/IkkiLandingStep.h"
#include "IkkiLandingComponent.generated.h"

class UIkkiCameraComponent;
class UIkkiFlightComponent;

/**
 * Se poser et redécoller (touche C). Un avion se pose sur un pad qu'il survole (AIkkiLandingPad) ;
 * un Tank (hybrides compris) se pose partout. Posés, tous roulent (FIkkiGroundDrive) : le Tank où il veut, les autres sur leur pad.
 * Ne déplace rien : UIkkiFlightComponent appelle Advance() et va à la place donnée.
 * Ne tourne que chez le pilote ; les autres voient le mouvement par les positions reçues, comme le reste du vol.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiLandingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiLandingSettings Settings;

	/** L'avion vient de se poser sur un pad (fenêtre de rachat). */
	FSimpleDelegate OnLandedOnPad;

	/** Touche C : se poser, ou redécoller (aussi pendant la descente). Un message dit pourquoi si ce n'est pas possible. */
	void Toggle();

	/** Fin immédiate, sans décoller (réapparition). */
	void Cancel();

	/** Vrai de la descente à la fin du décollage : le vol normal est suspendu. */
	bool IsActive() const { return Phase != EPhase::Flying; }

	/** Pareil pour n'importe quel acteur ; faux s'il ne sait pas se poser. */
	static bool IsLanding(const AActor* Actor);

	bool IsLanded() const { return Phase == EPhase::Landed; }
	bool IsLandedOnPad() const;

	/** Pareil pour n'importe quel acteur : on peut y ravitailler et changer ses pièces. */
	static bool IsOnPad(const AActor* Actor);

	/** Armes coupées : avion posé qui n'est pas un Tank. Su par la machine du pilote seulement, celle qui tire. */
	static bool AreWeaponsOff(const AActor* Actor);

	/** Mouvement brut de la souris, quand IsActive : tourne le Tank posé, sinon la vue. */
	void AddLookInput(const FVector2D& MouseDelta);

	/** Place de l'avion à cette image. Appelé une fois par image par le vol, seulement si IsActive. */
	FIkkiLandingStep Advance(float DeltaTime);

	/** Touches utiles maintenant (HUD) ; vide s'il n'y a rien à dire. */
	FString GetHint() const;

protected:
	virtual void BeginPlay() override;

private:
	enum class EPhase : uint8 { Flying, Descending, Landed, TakingOff };

	/** Courbe suivie en descente et au décollage : elle part à la vitesse de l'avion et arrive à la vitesse voulue. */
	struct FPath
	{
		FVector Start = FVector::ZeroVector;
		FVector StartTangent = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
		FVector EndTangent = FVector::ZeroVector;
		FQuat StartRotation = FQuat::Identity;
		FQuat EndRotation = FQuat::Identity;
		float Duration = 1.f;
		float Elapsed = 0.f;
	};

	void TryLand();
	void TakeOff(const FVector& Velocity);
	void Touchdown();
	FIkkiLandingStep FollowPath(float DeltaTime);
	/** Au sol : touches et souris, puis FIkkiGroundDrive (IkkiLandingComponentGround.cpp). */
	FIkkiLandingStep DriveOnGround(float DeltaTime);
	/** Z, S roulent, Q, D glissent sur le côté, la souris tourne le Tank. */
	FIkkiLandingStep DriveTank(float DeltaTime);
	/** Les autres : Z, S roulent, Q, D tournent, la souris ne bouge que la vue. */
	FIkkiLandingStep DriveOnPad(float DeltaTime);
	/** Vitesse demandée par Z et S, en cm/s (négative : recule). */
	float GetDriveSpeed(float Forward, float Backward) const;
	/** Donne View à la caméra : par rapport au nez, ou fixe dans le monde sur un pad (sauf Tank). */
	void UpdateCamera();
	/** Q et D, de -1 à 1. */
	float GetSideInput() const;
	void LeaveGround();

	bool IsTank() const;
	float GetBelly() const;
	/** Cap du nez, juste même sur le dos. */
	float GetHeading() const;
	void Tell(const FString& Text) const;

	EPhase Phase = EPhase::Flying;
	FPath Path;
	/** Vitesse rendue au vol à la fin du décollage. */
	float TakeOffSpeed = 0.f;
	FVector LastVelocity = FVector::ZeroVector;

	FIkkiGroundDrive Drive;
	/** Vue (droite, haut) par rapport au nez, ou dans le monde pour un avion posé sur son pad ; et rotation au sol pas encore faite, en degrés. */
	FVector2D View = FVector2D::ZeroVector;
	float PendingTurn = 0.f;
	/** La caméra regarde en ce moment une direction fixe du monde. */
	bool bWorldView = false;

	TWeakObjectPtr<UIkkiFlightComponent> Flight;
	TWeakObjectPtr<UIkkiCameraComponent> Camera;
};
