#include "Mobs/IkkiFlyingMob.h"

#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Mobs/IkkiMobWander.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "World/IkkiLootCrate.h"
#include "World/IkkiTerrainComponent.h"

namespace
{
	/** Vitesse à laquelle le mob se tourne vers son chemin (visuel seulement). */
	constexpr float MobTurnInterpSpeed = 1.5f;
}

AIkkiFlyingMob::AIkkiFlyingMob()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Petite silhouette d'avion, plus petite que celle du joueur.
	CreateBlock(TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(3.5f, 0.9f, 0.7f));
	CreateBlock(TEXT("Wings"), FVector(-30.f, 0.f, 0.f), FVector(1.2f, 5.5f, 0.12f));
	CreateBlock(TEXT("Fin"), FVector(-150.f, 0.f, 60.f), FVector(0.7f, 0.1f, 1.0f));

	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
	Health = CreateDefaultSubobject<UIkkiHealthComponent>(TEXT("Health"));

	// Réseau : la position n'est pas envoyée, seulement le chemin (quelques octets à chaque nouveau bout).
	// Toujours recopié, visible de loin. Peu de vérifications par seconde (200 mobs par zone) :
	// chaque changement (nouveau bout, abattu, réapparu) est envoyé tout de suite par ForceNetUpdate.
	bReplicates = true;
	SetReplicateMovement(false);
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
}

UStaticMeshComponent* AIkkiFlyingMob::CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale)
{
	UStaticMeshComponent* Block = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), Name, Location, Scale, true);
	// Comme les cibles : pas de collision avec les avions (voir AIkkiAircraftPawn).
	Block->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Blocks.Add(Block);
	return Block;
}

void AIkkiFlyingMob::Setup(const FIkkiMobSettings& InSettings, UIkkiTerrainComponent* InTerrain, float InZoneHalfSize, int32 Seed)
{
	Settings = InSettings;
	Terrain = InTerrain;
	ZoneHalfSize = InZoneHalfSize;
	Random.Initialize(Seed);
	Color = Settings.Color;
	MaxHealth = Settings.MaxHealth;
	MobScale = Settings.Scale;
}

void AIkkiFlyingMob::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIkkiFlyingMob, Leg);
	DOREPLIFETIME(AIkkiFlyingMob, bDown);
	DOREPLIFETIME(AIkkiFlyingMob, Color);
	DOREPLIFETIME(AIkkiFlyingMob, MaxHealth);
	DOREPLIFETIME(AIkkiFlyingMob, MobScale);
}

void AIkkiFlyingMob::BeginPlay()
{
	// Avant Super::BeginPlay : la vie démarre au maximum du mob.
	Health->MaxHealth = MaxHealth;
	SetActorScale3D(FVector(MobScale));
	Super::BeginPlay();

	for (UStaticMeshComponent* Block : Blocks)
	{
		UIkkiVisualLibrary::ApplyColor(Block, Color);
	}
	if (HasAuthority())
	{
		Health->OnDeath.AddUObject(this, &AIkkiFlyingMob::HandleDeath);
		Leg.Start = Leg.End = GetActorLocation();
		StartNextLeg();
	}
	ApplyDown();
}

float AIkkiFlyingMob::GetNetTime() const
{
	// Heure du serveur, connue aussi des joueurs : tous calculent la même position.
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return static_cast<float>(GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds());
}

void AIkkiFlyingMob::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDown)
	{
		return;
	}

	const float Now = GetNetTime();
	if (HasAuthority() && Leg.IsFinished(Now))
	{
		StartNextLeg();
	}

	SetActorLocation(Leg.GetLocation(Now));

	// Se tourne en douceur vers la direction du chemin (à plat, nez un peu levé ou baissé).
	const FVector Direction = FVector(Leg.End) - FVector(Leg.Start);
	if (!Direction.IsNearlyZero())
	{
		FRotator Wanted = Direction.Rotation();
		Wanted.Pitch = FMath::Clamp(Wanted.Pitch, -20.f, 20.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Wanted, DeltaSeconds, MobTurnInterpSpeed));
	}
}

void AIkkiFlyingMob::StartNextLeg()
{
	const UIkkiTerrainComponent* Ground = Terrain.Get();
	if (!Ground)
	{
		return;
	}
	Leg = IkkiMobWander::PickLeg(*GetWorld(), *Ground, Settings, ZoneHalfSize, FVector(Leg.End), GetNetTime(), Random);
	ForceNetUpdate();
}

void AIkkiFlyingMob::HandleDeath(AActor* DeadActor)
{
	bDown = true;
	ApplyDown();
	ForceNetUpdate();
	AIkkiLootCrate::Drop(GetWorld(), GetActorLocation(), Settings.LootSource, true);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AIkkiFlyingMob::Reappear, Settings.RespawnDelay, false);
}

void AIkkiFlyingMob::Reappear()
{
	// Réapparaît ailleurs dans la zone, avec toute sa vie.
	if (const UIkkiTerrainComponent* Ground = Terrain.Get())
	{
		const FVector Spot = IkkiMobWander::PickSpawnPoint(*Ground, Settings, ZoneHalfSize, Random);
		Leg.Start = Leg.End = Spot;
		SetActorLocation(Spot);
	}
	Health->ResetHealth();
	StartNextLeg();
	bDown = false;
	ApplyDown();
}

void AIkkiFlyingMob::ApplyDown()
{
	SetActorHiddenInGame(bDown);
	SetActorEnableCollision(!bDown);
}
