#include "Flight/IkkiHorizonComponent.h"

#include "Core/IkkiFlightMath.h"

void UIkkiHorizonComponent::ToggleMode()
{
	bAutoHorizon = !bAutoHorizon;
	PendingRelevel = 0.f;
}

void UIkkiHorizonComponent::RequestRelevel()
{
	if (!bAutoHorizon)
	{
		PendingRelevel += Settings.RelevelStepAngle;
	}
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

	if (PendingRelevel <= 0.f)
	{
		return 0.f;
	}
	if (FMath::Abs(Error) < 0.5f)
	{
		PendingRelevel = 0.f;
		return 0.f;
	}

	const float Step = FMath::Clamp(Error, -FMath::Min(MaxStep, PendingRelevel), FMath::Min(MaxStep, PendingRelevel));
	PendingRelevel -= FMath::Abs(Step);
	return Step;
}
