#include "Mobs/IkkiFlyingMob.h"

#include "Flight/IkkiEngineFlameComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "Mobs/IkkiMobWander.h"
#include "Net/UnrealNetwork.h"

AIkkiFlyingMob::AIkkiFlyingMob()
{
	// Petite silhouette d'avion, plus petite que celle du joueur.
	CreateBlock(TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(3.5f, 0.9f, 0.7f));
	CreateBlock(TEXT("Wings"), FVector(-30.f, 0.f, 0.f), FVector(1.2f, 5.5f, 0.12f));
	CreateBlock(TEXT("Fin"), FVector(-150.f, 0.f, 60.f), FVector(0.7f, 0.1f, 1.0f));

	Hull = CreateDefaultSubobject<UIkkiHullComponent>(TEXT("Hull"));
	Hull->SetupAttachment(GetRootComponent());
	Flame = CreateDefaultSubobject<UIkkiEngineFlameComponent>(TEXT("Flame"));
	Flame->SetupAttachment(Hull);
}

void AIkkiFlyingMob::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIkkiFlyingMob, HullId);
}

void AIkkiFlyingMob::BeginPlay()
{
	if (HasAuthority())
	{
		HullId = Settings.Hull;
	}
	Super::BeginPlay();
	if (!HullId.IsNone())
	{
		Hull->SetPlaceholder(GetBlocks());
		Hull->SetHull(HullId, FLinearColor::White);
	}
}

FIkkiMobLeg AIkkiFlyingMob::PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now)
{
	return IkkiMobWander::PickLeg(*GetWorld(), Ground, Settings, ZoneHalfSize, Roam, From, Now, Random);
}

FVector AIkkiFlyingMob::PickSpawnPoint(const UIkkiTerrainComponent& Ground)
{
	return IkkiMobWander::PickSpawnPoint(Ground, Settings, ZoneHalfSize, Roam, Random);
}
