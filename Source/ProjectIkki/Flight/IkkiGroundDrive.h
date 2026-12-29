#pragma once

#include "CoreMinimal.h"
#include "Flight/IkkiLandingStep.h"

class AActor;
struct FIkkiLandingSettings;

/**
 * Avion posé : reste sur le sol et, pour le Tank, y roule (avant, arrière, côtés) en épousant la pente.
 * Bloqué par les murs et les pentes trop raides ; tombe s'il roule dans le vide.
 * Ne déplace rien : donne la place à cette image (UIkkiLandingComponent).
 */
class FIkkiGroundDrive
{
public:
	/** L'avion vient de toucher le sol, avec ce cap. */
	void Enter(float InYaw);

	/** Tourne sur place, en degrés. */
	void Turn(float Degrees) { Yaw = FRotator::NormalizeAxis(Yaw + Degrees); }
	float GetYaw() const { return Yaw; }

	/** Input : avant (X) et droite (Y), de -1 à 1. Belly : distance du centre au dessous du modèle. */
	FIkkiLandingStep Advance(const AActor& Actor, const FIkkiLandingSettings& Settings, const FVector2D& Input, float Belly, float DeltaTime);

private:
	/** Retire du déplacement ce qui entrerait dans un mur. */
	FVector LimitByWalls(const AActor& Actor, const FIkkiLandingSettings& Settings, const FVector& Delta, float Belly) const;

	float Yaw = 0.f;
	/** Vitesse à plat, dans le monde. */
	FVector Velocity = FVector::ZeroVector;
	float FallSpeed = 0.f;
};
