#include "World/IkkiLootCrate.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Flight/IkkiAircraftPawn.h"
#include "Inventory/IkkiLootReceiverComponent.h"

namespace
{
	/** Distance à laquelle un avion ramasse la caisse, en cm. */
	constexpr float CratePickupRadius = 3000.f;
	/** Durée de vie d'une caisse, en secondes. */
	constexpr float CrateLifetime = 60.f;
	/** Rotation de la caisse, en degrés par seconde (pour la repérer). */
	constexpr float CrateSpinRate = 90.f;
}

AIkkiLootCrate::AIkkiLootCrate()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Box = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Box"), FVector::ZeroVector, FVector(4.f, 4.f, 4.f), false);

	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
	InitialLifeSpan = CrateLifetime;
}

void AIkkiLootCrate::Drop(UWorld* World, const FVector& Location, FName Source, bool bShared)
{
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UIkkiLootCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiLootCatalog>() : nullptr;
	if (!Catalog)
	{
		return;
	}
	FRandomStream Random(FMath::Rand());
	const FIkkiLoot Loot = Catalog->Roll(Source, Random);
	if (Loot.IsEmpty())
	{
		return;
	}

	const FTransform Transform(Location);
	AIkkiLootCrate* Crate = World->SpawnActorDeferred<AIkkiLootCrate>(AIkkiLootCrate::StaticClass(), Transform);
	Crate->Loot = Loot;
	Crate->bShared = bShared;
	Crate->SetReplicates(bShared);
	Crate->FinishSpawning(Transform);
}

void AIkkiLootCrate::BeginPlay()
{
	Super::BeginPlay();
	UIkkiVisualLibrary::ApplyColor(Box, FLinearColor(1.f, 0.8f, 0.1f));
}

void AIkkiLootCrate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AddActorLocalRotation(FRotator(0.f, CrateSpinRate * DeltaSeconds, 0.f));

	// Seule la machine qui a créé la caisse décide (le serveur pour une caisse partagée).
	if (!HasAuthority() || Loot.IsEmpty())
	{
		return;
	}
	APawn* Picker = FindPicker();
	UIkkiLootReceiverComponent* Receiver = Picker ? Picker->FindComponentByClass<UIkkiLootReceiverComponent>() : nullptr;
	if (Receiver)
	{
		Receiver->ClientReceiveLoot(Loot.Credits, Loot.Items);
		Loot = FIkkiLoot();
		Destroy();
	}
}

APawn* AIkkiLootCrate::FindPicker() const
{
	for (TActorIterator<AIkkiAircraftPawn> It(GetWorld()); It; ++It)
	{
		const bool bAllowed = bShared || It->IsLocallyControlled();
		if (bAllowed && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) <= FMath::Square(CratePickupRadius))
		{
			return *It;
		}
	}
	return nullptr;
}
