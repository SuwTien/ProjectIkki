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
