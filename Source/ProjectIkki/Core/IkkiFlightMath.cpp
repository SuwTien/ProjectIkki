#include "Core/IkkiFlightMath.h"

float IkkiFlightMath::GetRollToLevel(const FQuat& Orientation)
{
	const FVector Forward = Orientation.GetForwardVector();
	const FVector Up = Orientation.GetUpVector();

	// Le « haut » voulu : le ciel, débarrassé de sa part le long du nez.
	FVector DesiredUp = FVector::UpVector - Forward * FVector::DotProduct(Forward, FVector::UpVector);
	if (DesiredUp.SizeSquared() < 0.0025f)
	{
		return 0.f;
	}
	DesiredUp.Normalize();

	const float Sin = FVector::DotProduct(Forward, FVector::CrossProduct(Up, DesiredUp));
	const float Cos = FVector::DotProduct(Up, DesiredUp);
	return FMath::RadiansToDegrees(FMath::Atan2(Sin, Cos));
}

FQuat IkkiFlightMath::RollAroundNose(const FQuat& Orientation, float Degrees)
{
	return FQuat(Orientation.GetForwardVector(), FMath::DegreesToRadians(Degrees)) * Orientation;
}

bool IkkiFlightMath::SegmentCrossesDisc(const FVector& Center, const FVector& Axis, float Radius, const FVector& From, const FVector& To)
{
	const float DistFrom = FVector::DotProduct(From - Center, Axis);
	const float DistTo = FVector::DotProduct(To - Center, Axis);
	if (DistFrom * DistTo > 0.f || FMath::IsNearlyEqual(DistFrom, DistTo))
	{
		return false;
	}

	// Point où le segment coupe le plan du disque : il doit être dedans.
	const FVector Crossing = From + (To - From) * (DistFrom / (DistFrom - DistTo));
	return FVector::DistSquared(Crossing, Center) <= FMath::Square(Radius);
}
