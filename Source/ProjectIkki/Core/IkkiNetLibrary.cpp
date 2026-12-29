#include "Core/IkkiNetLibrary.h"

#include "GameFramework/Pawn.h"

namespace
{
	/** Écart accepté par le serveur entre l'avion qu'il voit et celui du pilote, en cm. */
	constexpr float ShotOriginTolerance = 30000.f;
}

bool IkkiNet::IsLocallySimulated(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsLocallyControlled();
}

bool IkkiNet::IsPlausibleShotOrigin(const AActor& Shooter, const FVector& Location)
{
	return FVector::DistSquared(Location, Shooter.GetActorLocation()) <= FMath::Square(ShotOriginTolerance);
}
