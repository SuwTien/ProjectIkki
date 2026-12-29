#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiCameraSettings.h"
#include "IkkiCameraComponent.generated.h"

class UCameraComponent;
class USpringArmComponent;

/**
 * Caméra : vue normale derrière l'avion, ou vue arrière (R maintenu) qui se place devant l'avion
 * et regarde derrière lui. Tant que R est maintenu, la souris fait tourner la caméra sur 360°.
 * Tourne seulement le bras de caméra (USpringArmComponent) de l'avion ; ne touche pas au vol.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiCameraComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiCameraSettings Settings;

	/** R maintenu : vue arrière, la souris tourne la caméra. Relâché : retour en vue normale. */
	void SetLookBackHeld(bool bHeld);

	bool IsLookBackHeld() const { return bLookBackHeld; }

	/** Vol en formation : la vue s'écarte du nez pour viser, en degrés (droite, haut). Inactif : vue normale. */
	void SetAimOffset(bool bActive, const FVector2D& Degrees);

	/** Virage en cours, de -1 à 1 (droite, haut) : la vue tourne un peu de ce côté, en douceur. Zéro : elle revient. Heaviness : lourdeur du vaisseau (1 = normal, 2 = deux fois plus lent). */
	void SetTurnLook(const FVector2D& Turn, float Heaviness)
	{
		TurnLookTarget = Turn;
		TurnHeaviness = Heaviness;
	}

	/** En vol : distance de la caméra selon la vitesse réelle de l'avion, en cm/s (CloseFollowBySpeed). */
	void SetFlightSpeed(float Speed);

	/** Au sol, en tourelle : distance de base. */
	void ClearFlightSpeed() { CloseFollowTarget = 0.f; }

	/** Mode tourelle : la caméra regarde dans cette direction du monde, sans suivre le nez de l'avion. Inactif : retour en vue normale. */
	void SetFreeView(bool bActive, const FRotator& WorldRotation);

	/** Direction affichée en ce moment, dans le monde. */
	FRotator GetViewRotation() const;

	/** Hauteur de la caméra au-dessus de la ligne de visée qui passe par l'avion, en cm. */
	float GetViewHeight() const;

	/** Saut arrière : la caméra colle à l'avion, sans retard de position. */
	void SetTightFollow(bool bTight) { bTightFollow = bTight; }

	/** Marche arrière : pareil ; en retard, la caméra se retrouverait dans l'avion qui recule. */
	void SetReverseFollow(bool bReverse) { bReverseFollow = bReverse; }

	/** Avion posé ou qui se pose : la caméra reste au-dessus de lui, et se rapproche au lieu de passer sous le sol. */
	void SetGroundView(bool bActive);

	/** Molette, utilisée seulement pendant la vue arrière : positif = rapprocher. */
	void AddZoomInput(float WheelDelta);

	/** Mouvement brut de la souris, utilisé seulement pendant la vue arrière. */
	void AddOrbitInput(const FVector2D& MouseDelta);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateTurnLook(float DeltaTime);
	/** Longueur du bras hors vue arrière, rapprochement compris. */
	float GetFollowLength() const;
	/** Au sol : monte le point que la caméra regarde, assez pour qu'elle reste plus haute que l'avion même quand elle regarde le ciel. */
	void UpdateGroundLift(float DeltaTime);

	TWeakObjectPtr<USpringArmComponent> Arm;
	TWeakObjectPtr<UCameraComponent> View;

	/** Rotation dans les virages : voulue, puis lissée deux fois pour partir et s'arrêter sans à-coup. */
	FVector2D TurnLookTarget = FVector2D::ZeroVector;
	FVector2D TurnLookEased = FVector2D::ZeroVector;
	FVector2D TurnLook = FVector2D::ZeroVector;
	/** Gauche-droite affiché : lissé une fois de plus. */
	float TurnLookYaw = 0.f;
	float TurnHeaviness = 1.f;

	/** Rapprochement voulu et actuel, en cm. */
	float CloseFollowTarget = 0.f;
	float CloseFollow = 0.f;

	bool bLookBackHeld = false;
	bool bAimOffset = false;
	bool bTightFollow = false;
	bool bReverseFollow = false;

	/** Avion posé, et avancement de ce passage (0 à 1). */
	bool bGroundView = false;
	float GroundBlend = 0.f;

	/** Vue libre (tourelle) : direction voulue, d'où on est parti, et avancement du passage (0 à 1). */
	bool bFreeView = false;
	FRotator FreeView = FRotator::ZeroRotator;
	FQuat FreeViewStart = FQuat::Identity;
	float FreeViewBlend = 0.f;

	/** Longueur du bras en vue normale, lue sur l'avion au démarrage. */
	float NormalArmLength = 0.f;

	/** Hauteur de la caméra hors virage, lue sur l'avion au démarrage. */
	float NormalHeight = 0.f;

	/** Distance de la caméra en vue arrière ; la molette la change, elle est gardée d'une fois sur l'autre. */
	float LookBackDistance = 0.f;

	/** Retard de suivi en vue normale, lu sur l'avion au démarrage. */
	float NormalLocationLagSpeed = 8.f;

	/** Inverse du retard de suivi actuel (proportionnel à la distance de retard) : varie en douceur. */
	float CurrentLagInverse = 0.f;

	/** Angle visé et angle actuel du bras, par rapport à l'avion (0, 0 = vue normale). */
	float TargetYaw = 0.f;
	float TargetPitch = 0.f;
	float CurrentYaw = 0.f;
	float CurrentPitch = 0.f;
};
