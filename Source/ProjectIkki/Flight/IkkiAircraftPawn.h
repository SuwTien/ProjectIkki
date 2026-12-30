#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "IkkiAircraftPawn.generated.h"

class UCameraComponent;
class USphereComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UIkkiAimComponent;
class UIkkiBoostComponent;
class UIkkiCannonComponent;
class UIkkiCameraComponent;
class UIkkiEngineFlameComponent;
class UIkkiEngineSoundComponent;
class UIkkiFlightComponent;
class UIkkiGroundSkimComponent;
class UIkkiMissileLauncherComponent;
class UIkkiHorizonComponent;
class UIkkiHullComponent;
class UIkkiLandingComponent;
class UIkkiRecoveryComponent;
class UIkkiRollComponent;
class UIkkiBombingComponent;
class UIkkiMineLayerComponent;
class UIkkiManeuverComponent;
class UIkkiTurretComponent;
class UIkkiTurretModelComponent;
class UIkkiStrafeComponent;
class UIkkiNetSyncComponent;
class UIkkiHealthComponent;
class UIkkiTargetableComponent;
class UIkkiNameTagComponent;
class UIkkiLoadoutComponent;
class UIkkiLootReceiverComponent;
class UIkkiMobShotReceiverComponent;
class UIkkiMissileHitComponent;
class UIkkiConditionComponent;
class UIkkiCrashDamageComponent;
class UIkkiSkillComponent;
class UIkkiXpReceiverComponent;
class UIkkiFluxComponent;
class UIkkiFormationFlightComponent;
class UIkkiCombatStateComponent;
class UIkkiMasteryXpComponent;

/**
 * Avion du joueur. Il ne fait qu'assembler ses composants :
 * collision, coque visible, caméra qui suit, et vol.
 */
UCLASS()
class PROJECTIKKI_API AIkkiAircraftPawn : public APawn
{
	GENERATED_BODY()

public:
	AIkkiAircraftPawn();

	UIkkiFlightComponent* GetFlight() const { return Flight; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USphereComponent> Collision;

	/** Racine du visuel : c'est elle qui s'incline dans les virages. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USceneComponent> VisualRoot;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	/** Modèle 3D nommé par le vaisseau ; sans lui, les blocs restent. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHullComponent> Hull;

	/** Flammes des réacteurs du modèle, selon la vitesse. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiEngineFlameComponent> Flame;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiCameraComponent> CameraControl;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiFlightComponent> Flight;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiStrafeComponent> Strafe;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHorizonComponent> Horizon;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiRecoveryComponent> Recovery;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiRollComponent> Roll;

	/** Volte-face et saut arrière (compétences). */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiManeuverComponent> Maneuver;

	/** Se poser sur un pad (ou partout, pour le Tank) et redécoller. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiLandingComponent> Landing;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiBombingComponent> Bombing;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMineLayerComponent> MineLayer;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiBoostComponent> Boost;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiGroundSkimComponent> GroundSkim;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiAimComponent> Aim;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiCannonComponent> Cannon;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMissileLauncherComponent> MissileLauncher;

	/** Mode tourelle du Tank : visée du canon à 360°, et la tourelle visible. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTurretComponent> Turret;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTurretModelComponent> TurretModel;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiNetSyncComponent> NetSync;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTargetableComponent> Targetable;

	/** Nom affiché au-dessus. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiNameTagComponent> NameTag;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiLoadoutComponent> Loadout;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiLootReceiverComponent> LootReceiver;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMobShotReceiverComponent> MobShotReceiver;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMissileHitComponent> MissileHit;

	/** Compétences : barre 1 à 0, buffs. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiSkillComponent> Skills;

	/** Expérience des mobs abattus, vers la progression du joueur. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiXpReceiverComponent> XpReceiver;

	/** En combat ou non. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiCombatStateComponent> CombatState;

	/** XP des maîtrises (niveaux gagnés à l'usage). */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMasteryXpComponent> MasteryXp;

	/** Jauge de Flux, que les compétences consomment. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiFluxComponent> FluxGauge;

	/** Usure gardée d'une map à l'autre. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiConditionComponent> Condition;

	/** Vie perdue en heurtant le décor. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiCrashDamageComponent> CrashDamage;

	/** Vol accroché au chef de la formation. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiFormationFlightComponent> FormationFlight;

	/** Sons du réacteur et du boost, pour le pilote. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiEngineSoundComponent> EngineSound;
};
