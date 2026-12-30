#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiFlightSettings.h"
#include "Flight/IkkiThrottle.h"
#include "IkkiFlightComponent.generated.h"

class UIkkiBoostComponent;
class UIkkiCameraComponent;
class UIkkiFormationFlightComponent;
class UIkkiGroundSkimComponent;
class UIkkiHorizonComponent;
class UIkkiLandingComponent;
class UIkkiManeuverComponent;
class UIkkiRollComponent;
class UIkkiSkillComponent;
class UIkkiStrafeComponent;
class UIkkiTurretComponent;
struct FIkkiFormationStep;

DECLARE_MULTICAST_DELEGATE_TwoParams(FIkkiOnImpact, const FHitResult& /*Hit*/, float /*Frontal : 0 = rasant, 1 = de face*/);

/**
 * Vol de base : vitesse (trois régimes), direction à la souris, inclinaison dans les virages.
 *
 * La souris déplace un curseur virtuel dans tout l'écran ; il reste là où on le laisse.
 * Plus il est loin du centre, plus l'avion tourne vite, jusqu'au bord du grand cercle (1) ; au-delà, virage maximal.
 * C'est le seul composant qui déplace l'avion : il ajoute la glissade du strafe et du tonneau,
 * le boost, le bonus du rase-mottes et les manœuvres (volte-face, saut arrière), et gère les chocs.
 * L'orientation est un quaternion libre : boucles complètes et vol sur le dos possibles.
 * Tangage et lacet tournent autour des axes de l'avion ; l'horizon (s'il existe) corrige le roulis.
 * En formation (UIkkiFormationFlightComponent), il va à la place donnée et la souris ne fait que viser.
 * Quand il se pose, au sol et au décollage (UIkkiLandingComponent), il va aussi à la place donnée.
 * En mode tourelle (UIkkiTurretComponent), il se fige en l'air, à plat.
 * L'inclinaison des virages et du strafe n'est appliquée qu'au visuel.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiFlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiFlightComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiFlightSettings Settings;

	/** Partie visuelle de l'avion, qui reçoit l'inclinaison. */
	void SetVisualRoot(USceneComponent* InVisualRoot);

	/** Mouvement brut de la souris depuis la dernière image. Limit : bord de l'écran, en rayons du grand cercle. */
	void AddSteerInput(const FVector2D& MouseDelta, const FVector2D& Limit);

	/** Déplace un curseur avec la souris sans sortir de l'écran (celui du vol, ou celui du choix d'une cible). */
	FVector2D MoveCursor(const FVector2D& Cursor, const FVector2D& MouseDelta, const FVector2D& Limit) const;

	void SetThrottle(EIkkiThrottle InThrottle);

	/** Vue arrière : l'avion va tout droit, le curseur reste où il est et reprend au retour. */
	void SetSteerSuspended(bool bSuspended);

	/** Position du curseur virtuel (1 = bord du cercle de pilotage, Y positif = vers le haut). Il peut en sortir, jusqu'aux bords de l'écran. */
	FVector2D GetSteerCursor() const { return SteerCursor; }

	FQuat GetOrientation() const { return Orientation; }

	/** Replace l'avion : position, cap, à plat, curseur au centre, vitesse normale. */
	void ResetState(const FVector& Location, float NewYaw);

	/** Inclinaison affichée (virage, strafe, tonneau), en degrés. */
	float GetVisualRoll() const;
	/** Tangage du modèle affiché, en degrés. */
	float GetVisualPitch() const;
	/** Lacet du modèle affiché, en degrés. */
	float GetVisualYaw() const;

	/** Vitesse vers l'avant, en cm/s ; négative en marche arrière. */
	float GetSpeed() const { return Speed; }
	EIkkiThrottle GetThrottle() const { return Throttle; }

	/** Vrai si S fait reculer maintenant : compétence Marche arrière en marche, S maintenu, pas de boost. */
	bool WantsReverse() const;

	/** Machine du pilote : à chaque image où l'avion touche un obstacle. */
	FIkkiOnImpact OnImpact;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Vitesse visée par les touches et le boost, sans le bonus de rase-mottes. */
	float GetTargetSpeed() const;
	float GetAcceleration() const;
	/** Ralentissement sur sa lancée, sans freiner avec S, en cm/s². Jamais plus fort que le freinage. */
	float GetCoastDeceleration() const;
	/** Virage maximal à la vitesse du moment, en degrés/s. Le bonus de rase-mottes ne le réduit pas. */
	float GetTurnRate() const;
	/** Amène TurnRate vers GetTurnRate() : une perte vient en douceur, un gain tout de suite. */
	void UpdateTurnRate(float DeltaTime);
	FVector2D GetEffectiveSteer() const;

	void UpdateSpeed(float DeltaTime);
	void UpdateRotation(float DeltaTime);
	/** Inclinaison visée du modèle, en degrés : virage à la souris et strafe. Visuel seulement. */
	float ComputeTargetBank(float TurnBank) const;
	/** Angle du modèle pour une commande de -1 à 1. Curve < 1 : fort dès un petit mouvement ; > 1 : surtout à la fin. */
	static float ShapeTilt(float Value, float MaxAngle, float Curve);
	/** Applique l'orientation, et l'inclinaison (avec le tonneau) sur le visuel. */
	void ApplyRotation();
	void Move(float DeltaTime);
	/** Déplace en glissant le long des obstacles ; OutHit = le choc, s'il y en a un. */
	void SweepMove(const FVector& Delta, FHitResult& OutHit);
	void SetFollowing(bool bNewFollowing);
	void FollowFormation(const FIkkiFormationStep& Step, float DeltaTime);
	/** Descente, sol et décollage. */
	void FollowLanding(float DeltaTime);
	/** Mode tourelle : freine vite, se remet à plat et reste en l'air. */
	void Hover(float DeltaTime);
	void HandleImpact(const FHitResult& Hit);
	/** Contre le sol ou le plafond : l'avion s'en éloigne, le nez (ou la queue, en marche arrière) remonte ou redescend. */
	void BounceOffFloor(bool bGround, bool bReversing);

	TWeakObjectPtr<USceneComponent> VisualRoot;

	/** Strafe facultatif : s'il existe, sa glissade et son inclinaison s'ajoutent au vol. */
	TWeakObjectPtr<UIkkiStrafeComponent> Strafe;

	/** Horizon facultatif : s'il existe, il corrige le roulis. */
	TWeakObjectPtr<UIkkiHorizonComponent> Horizon;

	/** Tonneau, boost et rase-mottes facultatifs. */
	TWeakObjectPtr<UIkkiRollComponent> Roll;
	TWeakObjectPtr<UIkkiBoostComponent> Boost;
	TWeakObjectPtr<UIkkiGroundSkimComponent> GroundSkim;

	/** Volte-face et saut arrière facultatifs. */
	TWeakObjectPtr<UIkkiManeuverComponent> Maneuver;

	/** Mode tourelle facultatif : l'avion se fige. */
	TWeakObjectPtr<UIkkiTurretComponent> Turret;

	/** Compétences facultatives : la marche arrière. */
	TWeakObjectPtr<UIkkiSkillComponent> Skills;

	/** Atterrissage facultatif : il donne la place de l'avion tant qu'il est actif. */
	TWeakObjectPtr<UIkkiLandingComponent> Landing;

	/** Vol en formation facultatif, et la caméra qu'il laisse viser. */
	TWeakObjectPtr<UIkkiFormationFlightComponent> FormationFlight;
	TWeakObjectPtr<UIkkiCameraComponent> CameraControl;
	bool bFollowing = false;

	FVector2D SteerCursor = FVector2D::ZeroVector;
	bool bSteerSuspended = false;
	EIkkiThrottle Throttle = EIkkiThrottle::Normal;
	float Speed = 0.f;
	/** Vitesse qu'aurait l'avion sans le bonus de rase-mottes, en cm/s : la maniabilité la suit. */
	float SpeedWithoutSkim = 0.f;
	/** Virage maximal appliqué, en degrés/s. */
	float TurnRate = 0.f;
	FQuat Orientation = FQuat::Identity;
	float Bank = 0.f;
	/** Inclinaison voulue par la souris (X = roulis, Y = nez levé, Z = nez tourné), en retard, surtout si le vaisseau est lourd. */
	FVector TurnLean = FVector::ZeroVector;
	/** Commande de virage appliquée à la direction : celle de la souris, en retard si le vaisseau est lourd. */
	FVector2D TurnSteer = FVector2D::ZeroVector;
	/** Nez du modèle levé (positif) ou baissé par rapport à la trajectoire, en degrés. */
	float VisualPitch = 0.f;
	/** Nez du modèle tourné vers la droite (positif) ou la gauche par rapport à la trajectoire, en degrés. */
	float VisualYaw = 0.f;
};
