#include "Flight/IkkiAircraftPawn.h"

#include "Camera/CameraComponent.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Camera/IkkiCameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiRecoveryComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Network/IkkiNetSyncComponent.h"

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

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(Collision);

	// Avion provisoire en blocs (axe X = avant). Le cube de base fait 100 cm de côté.
	CreateBlock(TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(3.0f, 0.6f, 0.5f));
	CreateBlock(TEXT("Wings"), FVector(-20.f, 0.f, 0.f), FVector(0.9f, 4.5f, 0.08f));
	CreateBlock(TEXT("Tailplane"), FVector(-130.f, 0.f, 0.f), FVector(0.5f, 1.6f, 0.06f));
	CreateBlock(TEXT("Fin"), FVector(-130.f, 0.f, 45.f), FVector(0.5f, 0.06f, 0.8f));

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
	Boost = CreateDefaultSubobject<UIkkiBoostComponent>(TEXT("Boost"));
	GroundSkim = CreateDefaultSubobject<UIkkiGroundSkimComponent>(TEXT("GroundSkim"));
	Aim = CreateDefaultSubobject<UIkkiAimComponent>(TEXT("Aim"));
	Cannon = CreateDefaultSubobject<UIkkiCannonComponent>(TEXT("Cannon"));
	MissileLauncher = CreateDefaultSubobject<UIkkiMissileLauncherComponent>(TEXT("MissileLauncher"));
	NetSync = CreateDefaultSubobject<UIkkiNetSyncComponent>(TEXT("NetSync"));

	// Les autres joueurs peuvent cibler et abattre cet avion.
	Health = CreateDefaultSubobject<UIkkiHealthComponent>(TEXT("Health"));
	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
}

UStaticMeshComponent* AIkkiAircraftPawn::CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale)
{
	UStaticMeshComponent* Block = UIkkiVisualLibrary::CreateBlock(this, VisualRoot, Name, Location, Scale, false);
	Blocks.Add(Block);
	return Block;
}

void AIkkiAircraftPawn::BeginPlay()
{
	Super::BeginPlay();

	Flight->SetVisualRoot(VisualRoot);
	NetSync->SetVisualRoot(VisualRoot);

	for (UStaticMeshComponent* Block : Blocks)
	{
		UIkkiVisualLibrary::ApplyColor(Block, FLinearColor(0.75f, 0.12f, 0.08f));
	}
}
