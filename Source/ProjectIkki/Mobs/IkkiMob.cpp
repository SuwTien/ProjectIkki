#include "Mobs/IkkiMob.h"

#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMobShot.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Mobs/IkkiMobAttackComponent.h"
#include "Mobs/IkkiMobGuardComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "World/IkkiTestArena.h"
#include "Net/UnrealNetwork.h"
#include "Progression/IkkiXpReceiverComponent.h"
#include "TimerManager.h"
#include "World/IkkiLootCrate.h"
#include "World/IkkiTerrainComponent.h"
#include "UI/NameTags/IkkiNameTagComponent.h"

namespace
{
	/** Vitesse à laquelle le mob se tourne vers son chemin (visuel seulement). */
	constexpr float MobTurnInterpSpeed = 1.5f;
	/** Hauteur de la caisse de butin au-dessus du mob abattu, en cm. */
	constexpr float MobLootDropHeight = 1000.f;
	/** Durée d'une fuite après un tir, en s. */
	constexpr float MobFleeDuration = 8.f;
}

AIkkiMob::AIkkiMob()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Silhouette : dans le constructeur de chaque variante (CreateBlock).
	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
	Health = CreateDefaultSubobject<UIkkiHealthComponent>(TEXT("Health"));
	Attack = CreateDefaultSubobject<UIkkiMobAttackComponent>(TEXT("Attack"));
	Guard = CreateDefaultSubobject<UIkkiMobGuardComponent>(TEXT("Guard"));
	NameTag = CreateDefaultSubobject<UIkkiNameTagComponent>(TEXT("NameTag"));
	NameTag->SetKind(EIkkiNameTagKind::Mob);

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
	Block->SetGenerateOverlapEvents(false); // Rien dans le jeu ne s'en sert, et c'est recalculé à chaque déplacement.
	Block->SetCanEverAffectNavigation(false); // Pareil : les mobs volent sans la navigation d'Unreal.
	Blocks.Add(Block);
	return Block;
}

void AIkkiMob::Setup(const FIkkiMobSettings& InSettings, UIkkiTerrainComponent* InTerrain, float InZoneHalfSize, const FIkkiMobRoam& InRoam, int32 Seed)
{
	Settings = InSettings;
	Roam = InRoam;
	Terrain = InTerrain;
	ZoneHalfSize = InZoneHalfSize;
	Random.Initialize(Seed);
	Color = Settings.Color;
	MaxHealth = Settings.MaxHealth;
	MobScale = Settings.Scale;
	MobName = Settings.Name;
	MobLevel = Settings.Level;
	MobEvasion = Settings.Evasion;
	Attack->Setup(Settings);
}

void AIkkiMob::SetPackMates(const TArray<AIkkiMob*>& Mates)
{
	PackMates.Reset();
	for (AIkkiMob* Mate : Mates)
	{
		if (Mate && Mate != this)
		{
			PackMates.Add(Mate);
		}
	}
}

void AIkkiMob::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIkkiMob, Leg);
	DOREPLIFETIME(AIkkiMob, bDown);
	DOREPLIFETIME(AIkkiMob, Color);
	DOREPLIFETIME(AIkkiMob, MaxHealth);
	DOREPLIFETIME(AIkkiMob, MobScale);
	DOREPLIFETIME(AIkkiMob, MobName);
	DOREPLIFETIME(AIkkiMob, MobLevel);
	DOREPLIFETIME(AIkkiMob, MobEvasion);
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
	NameTag->SetDisplayName(MobName);
	NameTag->SetLevel(MobLevel);
	Guard->Setup(MobLevel, MobEvasion);
	if (HasAuthority())
	{
		Health->SetDamageTakenFactor(1.f - Settings.Defense / 100.f);
		Health->OnDeath.AddUObject(this, &AIkkiMob::HandleDeath);
		Health->OnDamaged.AddUObject(this, &AIkkiMob::HandleDamaged);
		Leg.Start = Leg.End = GetActorLocation();
		StartNextLeg(GetActorLocation());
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

	if (const AIkkiMobShot* Shot = ChargeShot.Get())
	{
		SetActorLocationAndRotation(Shot->GetActorLocation(), Shot->GetActorRotation());
		return;
	}

	const float Now = GetNetTime();
	if (HasAuthority() && Leg.IsFinished(Now))
	{
		StartNextLeg(FVector(Leg.End));
	}

	// Se tourne en douceur vers la direction voulue par la variante. Un seul déplacement par image : chacun bouge tous les blocs.
	SetActorLocationAndRotation(GetLocationAt(Now), FMath::RInterpTo(GetActorRotation(), GetWantedRotation(), DeltaSeconds, MobTurnInterpSpeed));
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

void AIkkiMob::StartNextLeg(const FVector& From)
{
	const UIkkiTerrainComponent* Ground = GetTerrain();
	if (!Ground)
	{
		return;
	}
	Leg = PickNextLeg(*Ground, From, GetNetTime());
	ForceNetUpdate();
}

void AIkkiMob::HandleDeath(AActor* DeadActor)
{
	GoDown();
	// Expérience au dernier qui l'a touché (sans effet si c'est un autre mob).
	UIkkiXpReceiverComponent::GiveXp(LastAttacker.Get(), Settings.Xp);
	LastAttacker.Reset();
	// Caisse un peu au-dessus : celle d'un mob au sol reste attrapable en rase-mottes.
	AIkkiLootCrate::Drop(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, MobLootDropHeight), Settings.LootSource);
}

void AIkkiMob::StartCharge(AIkkiMobShot& Shot)
{
	ChargeShot = &Shot;
}

bool AIkkiMob::IsCharging() const
{
	return ChargeShot.IsValid();
}

void AIkkiMob::EndCharge()
{
	ChargeShot.Reset();
	if (HasAuthority())
	{
		Sacrifice();
	}
	else
	{
		SetActorHiddenInGame(true); // Le serveur confirme avec bDown, puis le fait réapparaître.
	}
}

void AIkkiMob::Sacrifice()
{
	if (!bDown)
	{
		GoDown();
	}
}

void AIkkiMob::GoDown()
{
	bDown = true;
	ApplyDown();
	Attack->ClearTarget();
	ForceNetUpdate();
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AIkkiMob::Reappear, Settings.RespawnDelay, false);
}

void AIkkiMob::HandleDamaged(AActor* DamageInstigator)
{
	LastAttacker = DamageInstigator;
	ReactToAttacker(DamageInstigator);
	// Entraide : tout le groupe réagit au tireur.
	if (Settings.bPackHelp)
	{
		for (const TWeakObjectPtr<AIkkiMob>& Mate : PackMates)
		{
			if (AIkkiMob* MateMob = Mate.Get(); MateMob && !MateMob->bDown)
			{
				MateMob->ReactToAttacker(DamageInstigator);
			}
		}
	}
}

void AIkkiMob::ReactToAttacker(AActor* DamageInstigator)
{
	if (Settings.Temper != EIkkiMobTemper::Flee)
	{
		Attack->NotifyDamaged(DamageInstigator);
		return;
	}
	if (!DamageInstigator || bDown)
	{
		return;
	}
	// Fuite : tout de suite, loin du tireur, plus vite, pendant quelques secondes.
	Roam.bFleeing = true;
	Roam.FleeFrom = FVector2D(DamageInstigator->GetActorLocation());
	StartNextLeg(GetActorLocation());
	GetWorldTimerManager().SetTimer(FleeTimer, this, &AIkkiMob::StopFleeing, MobFleeDuration, false);
}

void AIkkiMob::StopFleeing()
{
	Roam.bFleeing = false;
	GetWorldTimerManager().ClearTimer(FleeTimer);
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
	StopFleeing();
	StartNextLeg(FVector(Leg.End));
	bDown = false;
	ApplyDown();
}

void AIkkiMob::ApplyDown()
{
	// Abattu ou arrivé en pleine charge : le tir qui le portait s'arrête avec lui.
	if (AIkkiMobShot* Shot = bDown ? ChargeShot.Get() : nullptr)
	{
		ChargeShot.Reset();
		Shot->Destroy();
	}
	SetActorHiddenInGame(bDown);
	SetActorEnableCollision(!bDown);
}
