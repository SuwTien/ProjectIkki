#include "World/IkkiWarpPortal.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiFlightMath.h"
#include "Core/IkkiVisualLibrary.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Network/IkkiWarpComponent.h"
#include "World/IkkiZoneCatalog.h"

AIkkiWarpPortal::AIkkiWarpPortal()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	UIkkiVisualLibrary::CreateRing(this, GetRootComponent(), Radius, 600.f, 32, Segments);
}

void AIkkiWarpPortal::SetDestination(int32 InDestination)
{
	Destination = InDestination;
}

void AIkkiWarpPortal::BeginPlay()
{
	Super::BeginPlay();

	// Doré vers la ville, bleu vers l'accueil, violet vers une autre zone.
	const FLinearColor Color = Destination == IkkiZones::Town ? FLinearColor(1.f, 0.75f, 0.1f)
		: Destination == IkkiZones::Menu ? FLinearColor(0.1f, 0.5f, 1.f) : FLinearColor(0.55f, 0.2f, 1.f);
	for (UStaticMeshComponent* Segment : Segments)
	{
		UIkkiVisualLibrary::ApplyColor(Segment, Color);
	}
}

void AIkkiWarpPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Seul l'avion (ou le personnage) du joueur de cette machine déclenche (chaque joueur gère son propre passage).
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn || bTriggered)
	{
		return;
	}

	const FVector Location = Pawn->GetActorLocation();
	if (bHasLastLocation && IkkiFlightMath::SegmentCrossesDisc(GetActorLocation(), GetActorForwardVector(), GetScaledRadius(), LastPawnLocation, Location))
	{
		const APlayerController* Controller = Cast<APlayerController>(Pawn->GetController());
		if (UIkkiWarpComponent* Warp = Controller ? Controller->FindComponentByClass<UIkkiWarpComponent>() : nullptr)
		{
			bTriggered = true;
			Warp->RequestWarp(Destination);
		}
	}
	LastPawnLocation = Location;
	bHasLastLocation = true;
}
