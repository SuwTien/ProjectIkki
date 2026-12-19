#include "Flight/IkkiHorizonComponent.h"

#include "Core/IkkiFlightMath.h"

void UIkkiHorizonComponent::ToggleMode()
{
	bAutoHorizon = !bAutoHorizon;
}

void UIkkiHorizonComponent::SetRelevelHeld(bool bHeld)
{
	bRelevelHeld = bHeld;
}

float UIkkiHorizonComponent::ComputeRollCorrection(const FQuat& Orientation, float DeltaTime)
{
	const float Error = IkkiFlightMath::GetRollToLevel(Orientation);
	const float MaxStep = Settings.MaxLevelRollRate * DeltaTime;

	if (bAutoHorizon)
	{
		const float Step = Error * FMath::Min(1.f, Settings.AutoLevelStrength * DeltaTime);
		return FMath::Clamp(Step, -MaxStep, MaxStep);
	}

	if (!bRelevelHeld)
	{
		return 0.f;
	}

	const float RelevelStep = Settings.RelevelRollRate * DeltaTime;
	return FMath::Clamp(Error, -RelevelStep, RelevelStep);
}
