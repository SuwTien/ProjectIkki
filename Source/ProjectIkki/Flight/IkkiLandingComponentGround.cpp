// Suite de UIkkiLandingComponent : les commandes au sol, celles du Tank et celles des autres avions sur leur pad.
#include "Flight/IkkiLandingComponent.h"

#include "Camera/IkkiCameraComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "Skills/IkkiSkillComponent.h"
#include "World/IkkiLandingPad.h"

namespace
{
	/** Rotation du Tank gardée en réserve quand la souris va plus vite que lui, en degrés. */
	constexpr float LandingMaxPendingTurn = 45.f;
}

bool UIkkiLandingComponent::AreWeaponsOff(const AActor* Actor)
{
	const UIkkiLandingComponent* Landing = Actor ? Actor->FindComponentByClass<UIkkiLandingComponent>() : nullptr;
	return Landing && Landing->IsLanded() && !Landing->IsTank();
}

void UIkkiLandingComponent::AddLookInput(const FVector2D& MouseDelta)
{
	const FVector2D Degrees = MouseDelta * Settings.MouseSensitivity;
	View.Y = FMath::Clamp(View.Y + Degrees.Y, static_cast<double>(Settings.MinViewPitch), static_cast<double>(Settings.MaxViewPitch));
	if (IsLanded() && IsTank())
	{
		PendingTurn = FMath::Clamp(PendingTurn + static_cast<float>(Degrees.X), -LandingMaxPendingTurn, LandingMaxPendingTurn);
	}
	else
	{
		View.X = FRotator::NormalizeAxis(View.X + Degrees.X); // Tout autour de l'avion, sans butée.
	}
}

void UIkkiLandingComponent::UpdateCamera()
{
	if (!Camera.IsValid())
	{
		return;
	}
	// Sur son pad, l'avion tourne (Q, D) sans emmener la vue. R maintenu : la caméra tourne déjà librement.
	const bool bWorld = IsLanded() && !IsTank() && !Camera->IsLookBackHeld();
	if (bWorld || bWorldView) // Sinon on ne touche pas à la vue libre : la tourelle d'un Tank s'en sert.
	{
		Camera->SetFreeView(bWorld, FRotator(View.Y, View.X, 0.f));
	}
	bWorldView = bWorld;
	if (!bWorld)
	{
		Camera->SetAimOffset(true, IsLanded() && !IsTank() ? FVector2D::ZeroVector : View);
	}
}

FIkkiLandingStep UIkkiLandingComponent::DriveOnGround(float DeltaTime)
{
	return IsTank() ? DriveTank(DeltaTime) : DriveOnPad(DeltaTime);
}

FIkkiLandingStep UIkkiLandingComponent::DriveTank(float DeltaTime)
{
	const float Turn = FMath::Clamp(PendingTurn, -Settings.TurnRate * DeltaTime, Settings.TurnRate * DeltaTime);
	PendingTurn -= Turn;
	// La vue prise pendant la descente revient derrière l'avion : ensuite, la souris le tourne lui.
	View.X = FMath::FInterpTo(View.X, 0.0, DeltaTime, Settings.SlopeInterpSpeed);

	// En mode tourelle, il ne bouge pas : la souris tourne le canon.
	FVector2D Wanted = FVector2D::ZeroVector;
	if (!UIkkiTurretComponent::IsTurretOn(GetOwner()))
	{
		Drive.Turn(Turn);
		// Il avance à la vitesse normale de son moteur (fiche de l'avion et bonus des pièces compris). Sous son dôme, il ne fait que tourner.
		if (!UIkkiSkillComponent::IsDomeOn(GetOwner()))
		{
			Wanted.X = GetDriveSpeed(Flight->Settings.NormalSpeed, Settings.BackwardSpeed);
			Wanted.Y = GetSideInput() * Settings.SideSpeed;
		}
	}
	return Drive.Advance(*GetOwner(), Settings, Wanted, GetBelly(), nullptr, DeltaTime);
}

FIkkiLandingStep UIkkiLandingComponent::DriveOnPad(float DeltaTime)
{
	Drive.Turn(GetSideInput() * Settings.PadTurnRate * DeltaTime);
	const FVector2D Wanted(GetDriveSpeed(Settings.PadForwardSpeed, Settings.PadBackwardSpeed), 0.0);
	const AIkkiLandingPad* Pad = AIkkiLandingPad::FindUnder(GetWorld(), GetOwner()->GetActorLocation(), Settings.MaxHeight);
	return Drive.Advance(*GetOwner(), Settings, Wanted, GetBelly(), Pad, DeltaTime);
}

float UIkkiLandingComponent::GetDriveSpeed(float Forward, float Backward) const
{
	switch (Flight->GetThrottle())
	{
	case EIkkiThrottle::Fast: return Forward;
	case EIkkiThrottle::Slow: return -Backward;
	default: return 0.f;
	}
}

float UIkkiLandingComponent::GetSideInput() const
{
	const UIkkiStrafeComponent* Strafe = GetOwner()->FindComponentByClass<UIkkiStrafeComponent>();
	return Strafe ? Strafe->GetInput() : 0.f;
}
