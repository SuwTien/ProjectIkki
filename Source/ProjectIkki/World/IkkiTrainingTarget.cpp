#include "World/IkkiTrainingTarget.h"

#include "Combat/IkkiTargetableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/CollisionProfile.h"

AIkkiTrainingTarget::AIkkiTrainingTarget()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Même silhouette que l'avion provisoire, en plus gros pour bien la voir de loin.
	CreateBlock(TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(6.0f, 1.2f, 1.0f));
	CreateBlock(TEXT("Wings"), FVector(-40.f, 0.f, 0.f), FVector(1.8f, 9.0f, 0.16f));
	CreateBlock(TEXT("Fin"), FVector(-260.f, 0.f, 90.f), FVector(1.0f, 0.12f, 1.6f));

	Targetable = CreateDefaultSubobject<UIkkiTargetableComponent>(TEXT("Targetable"));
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
}
