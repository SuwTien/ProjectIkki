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
	/** Distance à laquelle la caisse file vers l'avion le plus proche (aimant), en cm. */
	constexpr float CrateAttractRadius = 150000.f;
	/** Vitesse de la caisse attirée : 600 km/h, plus vite que l'avion en boost, en cm/s. */
	constexpr float CrateAttractSpeed = 16700.f;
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

	// Aimant : la caisse file vers l'avion le plus proche. Chaque machine la fait bouger elle-même
	// (les avions sont aux mêmes endroits partout) ; ramasser reste décidé plus bas.
	if (const APawn* Nearest = FindNearestPlane(CrateAttractRadius))
	{
		const FVector ToPlane = Nearest->GetActorLocation() - GetActorLocation();
		const float Step = FMath::Min(ToPlane.Size(), CrateAttractSpeed * DeltaSeconds);
		AddActorWorldOffset(ToPlane.GetSafeNormal() * Step);
	}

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
	return FindNearestPlane(CratePickupRadius);
}

APawn* AIkkiLootCrate::FindNearestPlane(float Radius) const
{
	// Caisse locale (cible d'entraînement) : seulement l'avion de cette machine. Avion abattu (caché) : non.
	APawn* Best = nullptr;
	float BestDistSq = FMath::Square(Radius);
	for (TActorIterator<AIkkiAircraftPawn> It(GetWorld()); It; ++It)
	{
		const bool bAllowed = (bShared || It->IsLocallyControlled()) && !It->IsHidden();
		const float DistSq = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
		if (bAllowed && DistSq <= BestDistSq)
		{
			Best = *It;
			BestDistSq = DistSq;
		}
	}
	return Best;
}
