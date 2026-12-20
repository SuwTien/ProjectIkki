#include "World/IkkiRaceGate.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"

namespace
{
	constexpr int32 SegmentCount = 16;
}

AIkkiRaceGate::AIkkiRaceGate()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Cercle dans le plan YZ de l'acteur : chaque bloc (3 m d'épaisseur, visible de loin) est posé le long de la tangente.
	const float SegmentLength = 2.f * UE_PI * Radius / SegmentCount;
	for (int32 Index = 0; Index < SegmentCount; ++Index)
	{
		const float Angle = 2.f * UE_PI * Index / SegmentCount;
		const FVector Location(0.f, Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle));
		const FVector Tangent(0.f, -FMath::Sin(Angle), FMath::Cos(Angle));

		const FString Name = FString::Printf(TEXT("Segment%d"), Index);
		UStaticMeshComponent* Segment = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), *Name,
			Location, FVector(3.f, SegmentLength / 100.f, 3.f), false);
		Segment->SetRelativeRotation(FRotationMatrix::MakeFromXY(FVector::ForwardVector, Tangent).Rotator());
		Segments.Add(Segment);
	}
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
	const FVector Center = GetActorLocation();
	const FVector Axis = GetActorForwardVector();
	const float DistFrom = FVector::DotProduct(From - Center, Axis);
	const float DistTo = FVector::DotProduct(To - Center, Axis);
	if (DistFrom * DistTo > 0.f || FMath::IsNearlyEqual(DistFrom, DistTo))
	{
		return false;
	}

	// Point où le segment coupe le plan de l'anneau : il doit être dans le disque.
	const FVector Crossing = From + (To - From) * (DistFrom / (DistFrom - DistTo));
	return FVector::DistSquared(Crossing, Center) <= FMath::Square(Radius);
}
