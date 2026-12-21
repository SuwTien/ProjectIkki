#include "World/IkkiTrainingTarget.h"

#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "World/IkkiLootCrate.h"

AIkkiTrainingTarget::AIkkiTrainingTarget()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Même silhouette que l'avion provisoire, en plus gros pour bien la voir de loin.
	CreateBlock(TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(6.0f, 1.2f, 1.0f));
	CreateBlock(TEXT("Wings"), FVector(-40.f, 0.f, 0.f), FVector(1.8f, 9.0f, 0.16f));
	CreateBlock(TEXT("Fin"), FVector(-260.f, 0.f, 90.f), FVector(1.0f, 0.12f, 1.6f));

	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
	Health = CreateDefaultSubobject<UIkkiHealthComponent>(TEXT("Health"));
}

UStaticMeshComponent* AIkkiTrainingTarget::CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale)
{
	UStaticMeshComponent* Block = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), Name, Location, Scale, true);

	// Une cible est un avion : pas de collision entre avions (voir AIkkiAircraftPawn).
	Block->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Blocks.Add(Block);
	return Block;
}

void AIkkiTrainingTarget::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Block : Blocks)
	{
		UIkkiVisualLibrary::ApplyColor(Block, FLinearColor(1.f, 0.45f, 0.05f));
	}
	Health->OnDeath.AddUObject(this, &AIkkiTrainingTarget::HandleDeath);
}

void AIkkiTrainingTarget::HandleDeath(AActor* DeadActor)
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	// Chaque joueur a ses cibles : la caisse est pour lui seul.
	AIkkiLootCrate::Drop(GetWorld(), GetActorLocation(), TEXT("CIBLE"), false);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AIkkiTrainingTarget::Reappear, RespawnDelay, false);
}

void AIkkiTrainingTarget::Reappear()
{
	Health->ResetHealth();
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}
