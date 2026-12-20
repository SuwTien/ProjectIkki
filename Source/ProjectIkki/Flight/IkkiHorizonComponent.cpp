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

float UIkkiHorizonComponent::ComputeRollCorrection(const FQuat& Orientation, float PitchInput, float DeltaTime)
{
	const float Error = IkkiFlightMath::GetRollToLevel(Orientation);
	const float MaxStep = Settings.MaxLevelRollRate * DeltaTime;

	if (bAutoHorizon)
	{
		// En manœuvre : on laisse faire, l'avion se remettra droit une fois la souris relâchée.
		const float ManeuverRange = FMath::Max(Settings.ManeuverFullInput - Settings.ManeuverStartInput, KINDA_SMALL_NUMBER);
		const float Maneuver = FMath::Clamp((FMath::Abs(PitchInput) - Settings.ManeuverStartInput) / ManeuverRange, 0.f, 1.f);

		// Nez loin de l'horizontale : correction plus douce (nulle à la verticale).
		const FVector Forward = Orientation.GetForwardVector();
		const float NoseLevel = FMath::Sqrt(FMath::Max(0.f, 1.f - Forward.Z * Forward.Z));

		const float Strength = Settings.AutoLevelStrength * (1.f - Maneuver) * NoseLevel;
		const float Step = Error * FMath::Min(1.f, Strength * DeltaTime);
		return FMath::Clamp(Step, -MaxStep, MaxStep);
	}

	if (!bRelevelHeld)
	{
		return 0.f;
	}

	const float RelevelStep = Settings.RelevelRollRate * DeltaTime;
	return FMath::Clamp(Error, -RelevelStep, RelevelStep);
}
