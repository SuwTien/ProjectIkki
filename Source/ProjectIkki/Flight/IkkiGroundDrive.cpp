#include "Flight/IkkiGroundDrive.h"

#include "Data/IkkiLandingSettings.h"
#include "Engine/HitResult.h"
#include "Flight/IkkiGroundQuery.h"
#include "GameFramework/Actor.h"
#include "World/IkkiLandingPad.h"

namespace
{
	/** Sphère qui tient l'avion à distance des murs, et sa hauteur libre au-dessus du sol, en cm. */
	constexpr float DriveWallRadius = 200.f;
	constexpr float DriveWallClearance = 60.f;
	/** On cherche le sol d'un peu au-dessus de l'avion jusqu'à très bas, en cm. */
	constexpr float DriveSearchAbove = 150.f;
	constexpr float DriveSearchDepth = 600000.f;
	/** Petit creux : l'avion reste collé au sol au lieu de tomber, en cm. */
	constexpr float DriveSnapHeight = 40.f;
	/** Creux suivi en roulant, par cm avancé (descente d'environ 55°). */
	constexpr float DriveSnapSlope = 1.5f;
}

void FIkkiGroundDrive::Enter(float InYaw)
{
	Yaw = InYaw;
	Velocity = FVector::ZeroVector;
	FallSpeed = 0.f;
}

FVector FIkkiGroundDrive::LimitByWalls(const AActor& Actor, const FIkkiLandingSettings& Settings, const FVector& Delta, float Belly) const
{
	const FVector From = Actor.GetActorLocation() + Actor.GetActorUpVector() * (DriveWallRadius + DriveWallClearance - Belly);
	FVector Allowed = Delta;
	// Deux passages : contre le mur, puis contre un deuxième mur en glissant (un coin arrête l'avion).
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		FHitResult Hit;
		if (!IkkiGroundQuery::Sweep(Actor, From, From + Allowed, DriveWallRadius, Hit)
			|| IkkiGroundQuery::IsWalkable(Hit.Normal, Settings.MaxSlope) || FVector::DotProduct(Allowed, Hit.Normal) >= 0.0)
		{
			return Allowed;
		}
		Allowed = FVector::VectorPlaneProject(Allowed, Hit.Normal.GetSafeNormal2D());
	}
	FHitResult Last;
	const bool bCorner = IkkiGroundQuery::Sweep(Actor, From, From + Allowed, DriveWallRadius, Last)
		&& !IkkiGroundQuery::IsWalkable(Last.Normal, Settings.MaxSlope) && FVector::DotProduct(Allowed, Last.Normal) < -KINDA_SMALL_NUMBER;
	return bCorner ? FVector::ZeroVector : Allowed;
}

FIkkiLandingStep FIkkiGroundDrive::Advance(const AActor& Actor, const FIkkiLandingSettings& Settings, const FVector2D& Input, float Belly, const AIkkiLandingPad* Bounds, float DeltaTime)
{
	const FVector Current = Actor.GetActorLocation();
	const FRotator Heading(0.f, Yaw, 0.f);
	const FVector Wanted = Heading.Vector() * Input.X * (Input.X >= 0.0 ? Settings.ForwardSpeed : Settings.BackwardSpeed)
		+ FRotationMatrix(Heading).GetUnitAxis(EAxis::Y) * Input.Y * Settings.SideSpeed;
	Velocity = FMath::VInterpConstantTo(Velocity, Wanted, DeltaTime, Settings.GroundAcceleration);

	FVector Delta = Velocity * DeltaTime;
	if (!Delta.IsNearlyZero())
	{
		Delta = LimitByWalls(Actor, Settings, Delta, Belly);
		if (Bounds)
		{
			// Au bord du pad : l'avion s'arrête ou longe le bord. Jamais plus loin qu'un pas normal, même posé trop près du bord.
			const FVector Inside = Bounds->ClampInside(Current + Delta) - Current;
			Delta = FVector(Inside.X, Inside.Y, 0.0).GetClampedToMaxSize(Delta.Size());
		}
	}

	auto FindGround = [&Actor, &Current](const FVector& Move, FHitResult& OutHit)
	{
		const FVector From = Current + Move + FVector(0.f, 0.f, DriveSearchAbove + Move.Size() * DriveSnapSlope);
		return IkkiGroundQuery::FindSurface(Actor, From, DriveSearchDepth, OutHit);
	};
	FHitResult Ground;
	bool bGround = FindGround(Delta, Ground);
	const bool bTooSteep = bGround && !IkkiGroundQuery::IsWalkable(Ground.ImpactNormal, Settings.MaxSlope)
		&& IkkiGroundQuery::GetRestHeight(Ground, Belly) > Current.Z + 1.0;
	if (!Delta.IsNearlyZero() && (!bGround || bTooSteep))
	{
		// Falaise à monter, ou plus de sol : on ne bouge pas.
		Delta = FVector::ZeroVector;
		bGround = FindGround(Delta, Ground);
	}
	if (DeltaTime > 0.f)
	{
		Velocity = Delta / DeltaTime; // Contre un mur, la vitesse affichée tombe aussi.
	}

	FIkkiLandingStep Step;
	Step.Location = Current + Delta;
	FVector Up = FVector::UpVector;
	if (bGround)
	{
		const double Rest = IkkiGroundQuery::GetRestHeight(Ground, Belly);
		if (Current.Z - Rest <= DriveSnapHeight + Delta.Size() * DriveSnapSlope)
		{
			FallSpeed = 0.f;
			Step.Location.Z = Rest;
			Up = Ground.ImpactNormal;
		}
		else
		{
			FallSpeed += Settings.Gravity * DeltaTime;
			Step.Location.Z = FMath::Max(Rest, Current.Z - FallSpeed * DeltaTime);
		}
	}
	Step.Rotation = FMath::QInterpTo(Actor.GetActorQuat(), IkkiGroundQuery::GetRestRotation(Up, Yaw), DeltaTime, Settings.SlopeInterpSpeed);
	Step.Speed = Velocity.Size();
	return Step;
}
