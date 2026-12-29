#pragma once

#include "CoreMinimal.h"

/** Où est l'avion à cette image quand il se pose, roule ou décolle, et sa vitesse. */
struct FIkkiLandingStep
{
	FVector Location = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	/** En cm/s. */
	float Speed = 0.f;
};
