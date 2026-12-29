#include "Flight/IkkiGroundQuery.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "World/IkkiSea.h"

bool IkkiGroundQuery::FindSurface(const AActor& Actor, const FVector& From, float Depth, FHitResult& OutHit)
{
	const FCollisionQueryParams Params(FName(TEXT("IkkiSurface")), false, &Actor);
	return Actor.GetWorld()->LineTraceSingleByChannel(OutHit, From, From - FVector(0.f, 0.f, Depth), ECC_Pawn, Params);
}

bool IkkiGroundQuery::Sweep(const AActor& Actor, const FVector& From, const FVector& To, float Radius, FHitResult& OutHit)
{
	const FCollisionQueryParams Params(FName(TEXT("IkkiGroundSweep")), false, &Actor);
	return Actor.GetWorld()->SweepSingleByChannel(OutHit, From, To, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radius), Params);
}

bool IkkiGroundQuery::IsSea(const FHitResult& Surface)
{
	return Cast<AIkkiSea>(Surface.GetActor()) != nullptr;
}

bool IkkiGroundQuery::IsWalkable(const FVector& Normal, float MaxSlope)
{
	return Normal.Z >= FMath::Cos(FMath::DegreesToRadians(MaxSlope));
}

double IkkiGroundQuery::GetRestHeight(const FHitResult& Surface, float Belly)
{
	// Sur une pente, la verticale est plus longue que la distance au sol.
	return Surface.ImpactPoint.Z + Belly / FMath::Max(Surface.ImpactNormal.Z, 0.5);
}

FQuat IkkiGroundQuery::GetRestRotation(const FVector& Normal, float Yaw)
{
	return FRotationMatrix::MakeFromZX(Normal, FRotator(0.f, Yaw, 0.f).Vector()).ToQuat();
}
