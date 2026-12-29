#include "Flight/IkkiLandingComponent.h"

#include "Camera/IkkiCameraComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Engine/HitResult.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundQuery.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "Flight/IkkiManeuverComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Network/IkkiWarpComponent.h"
#include "World/IkkiLandingPad.h"

namespace
{
	constexpr float LandingMessageDuration = 3.f;
	/** Même taille que la sphère de l'avion en vol : la place qu'il lui faut, en cm. */
	constexpr float LandingClearRadius = 250.f;
	/** Pendant la descente, une petite sphère cherche le premier contact, en cm. */
	constexpr float LandingContactRadius = 40.f;
	/** Rotation au sol gardée en réserve quand la souris va plus vite que lui, en degrés. */
	constexpr float LandingMaxPendingTurn = 45.f;
}

void UIkkiLandingComponent::BeginPlay()
{
	Super::BeginPlay();
	Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();
	Camera = GetOwner()->FindComponentByClass<UIkkiCameraComponent>();
}

bool UIkkiLandingComponent::IsLanding(const AActor* Actor)
{
	const UIkkiLandingComponent* Landing = Actor ? Actor->FindComponentByClass<UIkkiLandingComponent>() : nullptr;
	return Landing && Landing->IsActive();
}

bool UIkkiLandingComponent::IsLandedOnPad() const
{
	return IsLanded() && AIkkiLandingPad::IsParkedOnPad(*GetOwner());
}

bool UIkkiLandingComponent::IsOnPad(const AActor* Actor)
{
	const UIkkiLandingComponent* Landing = Actor ? Actor->FindComponentByClass<UIkkiLandingComponent>() : nullptr;
	return Landing && Landing->IsLandedOnPad();
}

bool UIkkiLandingComponent::IsTank() const
{
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	return Loadout && Loadout->GetAircraftClasses().Contains(TEXT("T"));
}

float UIkkiLandingComponent::GetBelly() const
{
	const UIkkiHullComponent* Hull = GetOwner()->FindComponentByClass<UIkkiHullComponent>();
	return Hull ? Hull->GetBellyDepth() : LandingClearRadius;
}

float UIkkiLandingComponent::GetHeading() const
{
	return GetOwner()->GetActorForwardVector().Rotation().Yaw;
}

void UIkkiLandingComponent::Toggle()
{
	if (!Flight.IsValid() || GetOwner()->IsHidden()) // Caché : abattu.
	{
		return;
	}
	switch (Phase)
	{
	case EPhase::Flying: TryLand(); break;
	case EPhase::Descending: TakeOff(LastVelocity); break;
	case EPhase::Landed: TakeOff(FVector::ZeroVector); break;
	default: break;
	}
}

void UIkkiLandingComponent::TryLand()
{
	const AActor& Plane = *GetOwner();
	const FVector Location = Plane.GetActorLocation();
	const AIkkiLandingPad* Pad = AIkkiLandingPad::FindUnder(GetWorld(), Location, Settings.MaxHeight);
	if (!Pad && !IsTank())
	{
		Tell(TEXT("Survole un pad d'atterrissage pour te poser."));
		return;
	}

	FHitResult Ground;
	if (!Pad && !IkkiGroundQuery::FindSurface(Plane, Location, Settings.MaxHeight, Ground))
	{
		Tell(FString::Printf(TEXT("Trop haut pour se poser : descends sous %d m."), FMath::RoundToInt(Settings.MaxHeight / 100.f)));
		return;
	}
	const double Height = Location.Z - (Pad ? Pad->GetActorLocation().Z : Ground.ImpactPoint.Z);
	const float Duration = FMath::Clamp(static_cast<float>(Height) / FMath::Max(1.f, Settings.DescentSpeed), Settings.MinDuration, Settings.MaxDuration);

	// L'avion finit sa lancée : un tiers de ce qu'il aurait parcouru, sans dépasser puis revenir.
	const FVector Velocity = Plane.GetActorForwardVector() * Flight->GetSpeed();
	FVector Target = Location + FVector(Velocity.X, Velocity.Y, 0.f) * Duration / 3.f;
	if (Pad)
	{
		Target = Pad->ClampInside(Target);
	}
	else
	{
		FHitResult Wall;
		if (IkkiGroundQuery::Sweep(Plane, Location, Target, LandingClearRadius, Wall))
		{
			Target = Wall.bStartPenetrating ? Location : Wall.Location; // Juste devant l'obstacle.
		}
	}
	if (!IkkiGroundQuery::FindSurface(Plane, FVector(Target.X, Target.Y, Location.Z + 1.0), Settings.MaxHeight * 2.f, Ground)
		|| !IkkiGroundQuery::IsWalkable(Ground.ImpactNormal, Settings.MaxSlope))
	{
		Tell(TEXT("Trop en pente pour se poser ici."));
		return;
	}

	Path = FPath();
	Path.Start = Location;
	Path.End = FVector(Target.X, Target.Y, IkkiGroundQuery::GetRestHeight(Ground, GetBelly()));
	Path.StartTangent = Velocity * Duration;
	// En piqué : jamais plus bas que le sol visé avant la fin.
	Path.StartTangent.Z = FMath::Max(Path.StartTangent.Z, FMath::Min(0.0, 3.0 * (Path.End.Z - Path.Start.Z)));
	Path.StartRotation = Plane.GetActorQuat();
	Path.EndRotation = IkkiGroundQuery::GetRestRotation(Ground.ImpactNormal, GetHeading());
	Path.Duration = Duration;
	Phase = EPhase::Descending;
	LastVelocity = Velocity;
	View = FVector2D::ZeroVector;
	PendingTurn = 0.f;

	if (UIkkiRollComponent* Roll = Plane.FindComponentByClass<UIkkiRollComponent>())
	{
		Roll->ResetRoll();
	}
	if (UIkkiManeuverComponent* Maneuver = Plane.FindComponentByClass<UIkkiManeuverComponent>())
	{
		Maneuver->StopManeuver();
	}
	if (UIkkiFormationFlightComponent* Formation = Plane.FindComponentByClass<UIkkiFormationFlightComponent>())
	{
		Formation->Stop();
	}
	if (Camera.IsValid())
	{
		Camera->SetGroundView(true);
	}
}

void UIkkiLandingComponent::TakeOff(const FVector& Velocity)
{
	const AActor& Plane = *GetOwner();
	const FVector Location = Plane.GetActorLocation();
	const FRotator Level(0.f, GetHeading(), 0.f);
	const float Duration = FMath::Max(0.1f, Settings.TakeOffDuration);
	const float EndSpeed = Flight->Settings.NormalSpeed;

	Path = FPath();
	Path.Start = Location;
	Path.StartTangent = FVector(Velocity.X, Velocity.Y, 0.f) * Duration;
	Path.EndTangent = Level.Vector() * EndSpeed * Duration;
	Path.End = Location + FVector(0.f, 0.f, Settings.TakeOffHeight) + (Path.StartTangent + Path.EndTangent) * 0.5f;
	Path.StartRotation = Plane.GetActorQuat();
	Path.EndRotation = Level.Quaternion();
	Path.Duration = Duration;
	TakeOffSpeed = EndSpeed;

	FHitResult Wall;
	const FVector AboveGround = Location + FVector(0.f, 0.f, LandingClearRadius * 1.6f);
	if (IkkiGroundQuery::Sweep(Plane, AboveGround, Path.End, LandingClearRadius, Wall))
	{
		// Pas la place devant : tout droit vers le haut, puis l'avion repart doucement.
		Path.StartTangent = FVector::ZeroVector;
		Path.EndTangent = FVector::ZeroVector;
		Path.End = Location + FVector(0.f, 0.f, Settings.VerticalTakeOffHeight);
		Path.Duration = Duration * 1.5f;
		TakeOffSpeed = 0.f;
	}
	Phase = EPhase::TakingOff;
	View = FVector2D::ZeroVector;
}

void UIkkiLandingComponent::Touchdown()
{
	Phase = EPhase::Landed;
	Drive.Enter(GetHeading());
	if (AIkkiLandingPad::IsParkedOnPad(*GetOwner()))
	{
		OnLandedOnPad.ExecuteIfBound();
	}
}

void UIkkiLandingComponent::LeaveGround()
{
	Phase = EPhase::Flying;
	View = FVector2D::ZeroVector;
	PendingTurn = 0.f;
	if (Camera.IsValid())
	{
		Camera->SetGroundView(false);
		Camera->SetAimOffset(false, FVector2D::ZeroVector);
	}
}

void UIkkiLandingComponent::Cancel()
{
	if (IsActive())
	{
		LeaveGround();
	}
}

void UIkkiLandingComponent::AddLookInput(const FVector2D& MouseDelta)
{
	const FVector2D Degrees = MouseDelta * Settings.MouseSensitivity;
	View.Y = FMath::Clamp(View.Y + Degrees.Y, static_cast<double>(Settings.MinViewPitch), static_cast<double>(Settings.MaxViewPitch));
	if (IsLanded())
	{
		PendingTurn = FMath::Clamp(PendingTurn + static_cast<float>(Degrees.X), -LandingMaxPendingTurn, LandingMaxPendingTurn);
	}
	else
	{
		View.X = FMath::Clamp(View.X + Degrees.X, -180.0, 180.0);
	}
}

FIkkiLandingStep UIkkiLandingComponent::Advance(float DeltaTime)
{
	if (Camera.IsValid())
	{
		Camera->SetAimOffset(true, View);
	}
	return IsLanded() ? DriveOnGround(DeltaTime) : FollowPath(DeltaTime);
}

FIkkiLandingStep UIkkiLandingComponent::DriveOnGround(float DeltaTime)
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
		const EIkkiThrottle Throttle = Flight->GetThrottle();
		if (Throttle == EIkkiThrottle::Fast)
		{
			// Le Tank avance à la vitesse normale de son moteur (fiche de l'avion et bonus des pièces compris).
			Wanted.X = IsTank() ? Flight->Settings.NormalSpeed : Settings.ForwardSpeed;
		}
		else if (Throttle == EIkkiThrottle::Slow)
		{
			Wanted.X = -Settings.BackwardSpeed;
		}
		const UIkkiStrafeComponent* Strafe = GetOwner()->FindComponentByClass<UIkkiStrafeComponent>();
		Wanted.Y = Strafe ? Strafe->GetInput() * Settings.SideSpeed : 0.0;
	}
	// Seul le Tank peut quitter le pad ; les autres y roulent doucement.
	const AIkkiLandingPad* Bounds = nullptr;
	if (!IsTank())
	{
		Bounds = AIkkiLandingPad::FindUnder(GetWorld(), GetOwner()->GetActorLocation(), Settings.MaxHeight);
		Wanted *= Settings.PadSpeedFactor;
	}
	return Drive.Advance(*GetOwner(), Settings, Wanted, GetBelly(), Bounds, DeltaTime);
}

FIkkiLandingStep UIkkiLandingComponent::FollowPath(float DeltaTime)
{
	const FVector Current = GetOwner()->GetActorLocation();
	FIkkiLandingStep Step;
	Step.Location = Current;
	Step.Rotation = GetOwner()->GetActorQuat();
	if (DeltaTime <= 0.f)
	{
		return Step;
	}

	Path.Elapsed += DeltaTime;
	const float Progress = FMath::Min(1.f, Path.Elapsed / Path.Duration);
	const FVector Next = FMath::CubicInterp(Path.Start, Path.StartTangent, Path.End, Path.EndTangent, Progress);

	FHitResult Contact;
	if (Phase == EPhase::Descending && IkkiGroundQuery::Sweep(*GetOwner(), Current, Next, FMath::Min(LandingContactRadius, GetBelly() * 0.5f), Contact)
		&& !Contact.bStartPenetrating)
	{
		// Quelque chose avant la fin : une bosse où l'on peut se poser, sinon on remonte.
		if (IkkiGroundQuery::IsWalkable(Contact.ImpactNormal, Settings.MaxSlope) && (IsTank() || Cast<AIkkiLandingPad>(Contact.GetActor())))
		{
			Touchdown();
		}
		else
		{
			TakeOff(FVector::ZeroVector);
		}
		return Step;
	}

	Step.Location = Next;
	Step.Rotation = FQuat::Slerp(Path.StartRotation, Path.EndRotation, FMath::SmoothStep(0.f, 1.f, Progress));
	LastVelocity = (Next - Current) / DeltaTime;
	Step.Speed = LastVelocity.Size();
	if (Progress >= 1.f)
	{
		if (Phase == EPhase::Descending)
		{
			// Le vol pose l'avion après cet appel : on l'y met déjà, pour savoir s'il est sur un pad.
			GetOwner()->SetActorLocationAndRotation(Step.Location, Step.Rotation);
			Touchdown();
			Step.Speed = 0.f;
		}
		else
		{
			LeaveGround();
			Step.Speed = TakeOffSpeed;
		}
	}
	return Step;
}

FString UIkkiLandingComponent::GetHint() const
{
	if (IsLanded())
	{
		FString Hint = TEXT("C : d\u00E9coller   Z S Q D : rouler");
		if (IsLandedOnPad())
		{
			Hint += TEXT("   E : ravitailler   I : changer ses pi\u00E8ces");
		}
		return Hint;
	}
	if (IsActive() || GetOwner()->IsHidden())
	{
		return FString();
	}
	if (AIkkiLandingPad::FindUnder(GetWorld(), GetOwner()->GetActorLocation(), Settings.MaxHeight))
	{
		return TEXT("C : se poser sur le pad");
	}
	const UIkkiGroundSkimComponent* Skim = GetOwner()->FindComponentByClass<UIkkiGroundSkimComponent>();
	return Skim && Skim->GetHeight() <= Settings.TankHintHeight && IsTank() ? TEXT("C : se poser") : FString();
}

void UIkkiLandingComponent::Tell(const FString& Text) const
{
	UIkkiWarpComponent::ShowMessageTo(Cast<APawn>(GetOwner()), Text, LandingMessageDuration);
}
