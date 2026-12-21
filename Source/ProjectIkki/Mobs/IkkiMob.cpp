#include "Mobs/IkkiMob.h"

#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Mobs/IkkiMobAttackComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "World/IkkiTestArena.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "World/IkkiLootCrate.h"
#include "World/IkkiTerrainComponent.h"

namespace
{
	/** Vitesse à laquelle le mob se tourne vers son chemin (visuel seulement). */
	constexpr float MobTurnInterpSpeed = 1.5f;
	/** Hauteur de la caisse de butin au-dessus du mob abattu, en cm. */
	constexpr float MobLootDropHeight = 1000.f;
}

AIkkiMob::AIkkiMob()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Silhouette : dans le constructeur de chaque variante (CreateBlock).
	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
	Health = CreateDefaultSubobject<UIkkiHealthComponent>(TEXT("Health"));
	Attack = CreateDefaultSubobject<UIkkiMobAttackComponent>(TEXT("Attack"));

	// Réseau : la position n'est pas envoyée, seulement le chemin (quelques octets à chaque nouveau bout).
	// Toujours recopié, visible de loin. Peu de vérifications par seconde (200 mobs par zone) :
	// chaque changement (nouveau bout, abattu, réapparu) est envoyé tout de suite par ForceNetUpdate.
	bReplicates = true;
	SetReplicateMovement(false);
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
}

UStaticMeshComponent* AIkkiMob::CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale)
{
	UStaticMeshComponent* Block = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), Name, Location, Scale, true);
	// Comme les cibles : pas de collision avec les avions (voir AIkkiAircraftPawn).
	Block->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Blocks.Add(Block);
	return Block;
}

void AIkkiMob::Setup(const FIkkiMobSettings& InSettings, UIkkiTerrainComponent* InTerrain, float InZoneHalfSize, int32 Seed)
{
	Settings = InSettings;
	Terrain = InTerrain;
	ZoneHalfSize = InZoneHalfSize;
	Random.Initialize(Seed);
	Color = Settings.Color;
	MaxHealth = Settings.MaxHealth;
	MobScale = Settings.Scale;
	Attack->Setup(Settings);
}

void AIkkiMob::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIkkiMob, Leg);
	DOREPLIFETIME(AIkkiMob, bDown);
	DOREPLIFETIME(AIkkiMob, Color);
	DOREPLIFETIME(AIkkiMob, MaxHealth);
	DOREPLIFETIME(AIkkiMob, MobScale);
}

void AIkkiMob::BeginPlay()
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
		Health->OnDeath.AddUObject(this, &AIkkiMob::HandleDeath);
		Health->OnDamaged.AddUObject(this, &AIkkiMob::HandleDamaged);
		Leg.Start = Leg.End = GetActorLocation();
		StartNextLeg();
	}
	ApplyDown();
}

float AIkkiMob::GetNetTime() const
{
	// Heure du serveur, connue aussi des joueurs : tous calculent la même position.
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return static_cast<float>(GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds());
}

void AIkkiMob::Tick(float DeltaSeconds)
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

	SetActorLocation(GetLocationAt(Now));
	// Se tourne en douceur vers la direction voulue par la variante.
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), GetWantedRotation(), DeltaSeconds, MobTurnInterpSpeed));
}

FRotator AIkkiMob::GetWantedRotation() const
{
	// Vers la fin du chemin, à plat, nez un peu levé ou baissé.
	const FVector Direction = FVector(Leg.End) - FVector(Leg.Start);
	if (Direction.IsNearlyZero())
	{
		return GetActorRotation();
	}
	FRotator Wanted = Direction.Rotation();
	Wanted.Pitch = FMath::Clamp(Wanted.Pitch, -20.f, 20.f);
	return Wanted;
}

const UIkkiTerrainComponent* AIkkiMob::GetTerrain() const
{
	if (!Terrain.IsValid())
	{
		if (TActorIterator<AIkkiTestArena> Arena(GetWorld()); Arena)
		{
			Terrain = Arena->GetTerrain();
		}
	}
	return Terrain.Get();
}

void AIkkiMob::StartNextLeg()
{
	const UIkkiTerrainComponent* Ground = GetTerrain();
	if (!Ground)
	{
		return;
	}
	Leg = PickNextLeg(*Ground, FVector(Leg.End), GetNetTime());
	ForceNetUpdate();
}

void AIkkiMob::HandleDeath(AActor* DeadActor)
{
	bDown = true;
	ApplyDown();
	Attack->ClearTarget();
	ForceNetUpdate();
	// Caisse un peu au-dessus : celle d'un mob au sol reste attrapable en rase-mottes.
	AIkkiLootCrate::Drop(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, MobLootDropHeight), Settings.LootSource, true);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AIkkiMob::Reappear, Settings.RespawnDelay, false);
}

void AIkkiMob::HandleDamaged(AActor* DamageInstigator)
{
	Attack->NotifyDamaged(DamageInstigator);
}

void AIkkiMob::Reappear()
{
	// Réapparaît ailleurs dans la zone, avec toute sa vie.
	if (const UIkkiTerrainComponent* Ground = GetTerrain())
	{
		const FVector Spot = PickSpawnPoint(*Ground);
		Leg.Start = Leg.End = Spot;
		SetActorLocation(Spot);
	}
	Health->ResetHealth();
	StartNextLeg();
	bDown = false;
	ApplyDown();
}

void AIkkiMob::ApplyDown()
{
	SetActorHiddenInGame(bDown);
	SetActorEnableCollision(!bDown);
}
