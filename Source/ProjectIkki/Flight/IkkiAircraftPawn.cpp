#include "Flight/IkkiAircraftPawn.h"

#include "Camera/CameraComponent.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiCombatStateComponent.h"
#include "Combat/IkkiCrashDamageComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Combat/IkkiTurretModelComponent.h"
#include "Combat/IkkiBombingComponent.h"
#include "Combat/IkkiMineLayerComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Camera/IkkiCameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiEngineFlameComponent.h"
#include "Flight/IkkiEngineSoundComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiManeuverComponent.h"
#include "Flight/IkkiRecoveryComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Inventory/IkkiLootReceiverComponent.h"
#include "Combat/IkkiMobShotReceiverComponent.h"
#include "Combat/IkkiMissileHitComponent.h"
#include "Mastery/IkkiMasteryXpComponent.h"
#include "Network/IkkiNetSyncComponent.h"
#include "Progression/IkkiXpReceiverComponent.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillComponent.h"
#include "Supply/IkkiConditionComponent.h"
#include "UI/NameTags/IkkiNameTagComponent.h"

AIkkiAircraftPawn::AIkkiAircraftPawn()
{
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(250.f);
	Collision->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);

	// Pas de collision entre avions (autres joueurs, cibles) : seulement avec le décor et le sol.
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	SetRootComponent(Collision);

	// Réseau : la position n'est pas envoyée par Unreal mais par NetSync (état compact, 30 fois par seconde).
	bReplicates = true;
	SetReplicateMovement(false);
	SetNetUpdateFrequency(30.f);
	// Sinon Unreal retire l'avion des autres écrans au-delà de 150 m : plus de point au loin, ni de vie dans la formation.
	bAlwaysRelevant = true;

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(Collision);

	UIkkiVisualLibrary::CreatePlaceholderShip(this, VisualRoot, Blocks);
	Hull = CreateDefaultSubobject<UIkkiHullComponent>(TEXT("Hull"));
	Hull->SetupAttachment(VisualRoot);
	Flame = CreateDefaultSubobject<UIkkiEngineFlameComponent>(TEXT("Flame"));
	Flame->SetupAttachment(Hull);

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(Collision);
	CameraArm->TargetArmLength = 1400.f;
	CameraArm->SocketOffset = FVector(0.f, 0.f, 300.f);
	CameraArm->bUsePawnControlRotation = false;
	CameraArm->bDoCollisionTest = false;
	CameraArm->bEnableCameraLag = true;
	CameraArm->CameraLagSpeed = 8.f;
	CameraArm->bEnableCameraRotationLag = true;
	CameraArm->CameraRotationLagSpeed = 6.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);

	CameraControl = CreateDefaultSubobject<UIkkiCameraComponent>(TEXT("CameraControl"));

	Flight = CreateDefaultSubobject<UIkkiFlightComponent>(TEXT("Flight"));
	Strafe = CreateDefaultSubobject<UIkkiStrafeComponent>(TEXT("Strafe"));
	Horizon = CreateDefaultSubobject<UIkkiHorizonComponent>(TEXT("Horizon"));
	Recovery = CreateDefaultSubobject<UIkkiRecoveryComponent>(TEXT("Recovery"));
	Roll = CreateDefaultSubobject<UIkkiRollComponent>(TEXT("Roll"));
	Maneuver = CreateDefaultSubobject<UIkkiManeuverComponent>(TEXT("Maneuver"));
	Landing = CreateDefaultSubobject<UIkkiLandingComponent>(TEXT("Landing"));
	Boost = CreateDefaultSubobject<UIkkiBoostComponent>(TEXT("Boost"));
	GroundSkim = CreateDefaultSubobject<UIkkiGroundSkimComponent>(TEXT("GroundSkim"));
	Aim = CreateDefaultSubobject<UIkkiAimComponent>(TEXT("Aim"));
	Cannon = CreateDefaultSubobject<UIkkiCannonComponent>(TEXT("Cannon"));
	MissileLauncher = CreateDefaultSubobject<UIkkiMissileLauncherComponent>(TEXT("MissileLauncher"));
	Bombing = CreateDefaultSubobject<UIkkiBombingComponent>(TEXT("Bombing"));
	MineLayer = CreateDefaultSubobject<UIkkiMineLayerComponent>(TEXT("MineLayer"));
	Turret = CreateDefaultSubobject<UIkkiTurretComponent>(TEXT("Turret"));
	TurretModel = CreateDefaultSubobject<UIkkiTurretModelComponent>(TEXT("TurretModel"));
	TurretModel->SetupAttachment(Collision);
	TurretModel->CreateParts(this, *Turret);
	NetSync = CreateDefaultSubobject<UIkkiNetSyncComponent>(TEXT("NetSync"));

	// Les autres joueurs peuvent cibler et abattre cet avion.
	Health = CreateDefaultSubobject<UIkkiHealthComponent>(TEXT("Health"));
	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
	// Repérable de loin à toute distance, en gris foncé (choix de Ced) : on retrouve les autres joueurs sur la carte.
	Targetable->SetAlwaysVisible(true);
	Targetable->SetMarkerColor(FLinearColor(0.12f, 0.12f, 0.12f));

	// Classe et équipement monté (inventaire) : changent vitesses, vie, dégâts et portée.
	Loadout = CreateDefaultSubobject<UIkkiLoadoutComponent>(TEXT("Loadout"));

	// Butin des caisses ramassées (crédits, objets) vers l'inventaire du joueur.
	LootReceiver = CreateDefaultSubobject<UIkkiLootReceiverComponent>(TEXT("LootReceiver"));
	MobShotReceiver = CreateDefaultSubobject<UIkkiMobShotReceiverComponent>(TEXT("MobShotReceiver"));
	MissileHit = CreateDefaultSubobject<UIkkiMissileHitComponent>(TEXT("MissileHit"));
	CrashDamage = CreateDefaultSubobject<UIkkiCrashDamageComponent>(TEXT("CrashDamage"));

	// Compétences (barre 1 à 0) et buffs.
	Skills = CreateDefaultSubobject<UIkkiSkillComponent>(TEXT("Skills"));

	// Expérience des mobs abattus.
	XpReceiver = CreateDefaultSubobject<UIkkiXpReceiverComponent>(TEXT("XpReceiver"));

	// Niveaux gagnés à l'usage.
	CombatState = CreateDefaultSubobject<UIkkiCombatStateComponent>(TEXT("CombatState"));
	MasteryXp = CreateDefaultSubobject<UIkkiMasteryXpComponent>(TEXT("MasteryXp"));

	// Flux : la jauge des compétences.
	FluxGauge = CreateDefaultSubobject<UIkkiFluxComponent>(TEXT("FluxGauge"));
	Condition = CreateDefaultSubobject<UIkkiConditionComponent>(TEXT("Condition"));

	FormationFlight = CreateDefaultSubobject<UIkkiFormationFlightComponent>(TEXT("FormationFlight"));
	EngineSound = CreateDefaultSubobject<UIkkiEngineSoundComponent>(TEXT("EngineSound"));
	NameTag = CreateDefaultSubobject<UIkkiNameTagComponent>(TEXT("NameTag"));
	NameTag->SetKind(EIkkiNameTagKind::FlyingPlayer);
}

void AIkkiAircraftPawn::BeginPlay()
{
	Super::BeginPlay();

	Flight->SetVisualRoot(VisualRoot);
	NetSync->SetVisualRoot(VisualRoot);
	Hull->SetPlaceholder(Blocks);

	for (UStaticMeshComponent* Block : Blocks)
	{
		UIkkiVisualLibrary::ApplyColor(Block, UIkkiVisualLibrary::GetShipColor());
	}
}
