#include "World/IkkiRaceGate.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiFlightMath.h"
#include "Core/IkkiVisualLibrary.h"

AIkkiRaceGate::AIkkiRaceGate()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Blocs de 3 m d'épaisseur : visibles de loin.
	UIkkiVisualLibrary::CreateRing(this, GetRootComponent(), Radius, 300.f, 16, Segments);
}

void AIkkiRaceGate::SetHighlighted(bool bHighlighted)
{
	const FLinearColor Color = bHighlighted ? FLinearColor(0.1f, 1.f, 0.2f) : FLinearColor(0.45f, 0.45f, 0.5f);
	for (UStaticMeshComponent* Segment : Segments)
	{
		UIkkiVisualLibrary::ApplyColor(Segment, Color);
	}
}

bool AIkkiRaceGate::HasBeenCrossed(const FVector& From, const FVector& To) const
{
	return IkkiFlightMath::SegmentCrossesDisc(GetActorLocation(), GetActorForwardVector(), Radius, From, To);
}
