#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "IkkiMobLeg.generated.h"

/**
 * Un bout de chemin d'un mob : de Start à End, commencé à StartTime (heure du serveur) et long de Duration.
 * Le serveur choisit les bouts et les recopie ; chaque machine calcule elle-même la position à tout instant :
 * le mob glisse sans à-coups, et seuls quelques octets passent par le réseau à chaque nouveau bout.
 */
USTRUCT()
struct PROJECTIKKI_API FIkkiMobLeg
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize Start = FVector::ZeroVector;

	UPROPERTY()
	FVector_NetQuantize End = FVector::ZeroVector;

	UPROPERTY()
	float StartTime = 0.f;

	UPROPERTY()
	float Duration = 0.f;

	/** Position à cet instant (ralentit en douceur au départ et à l'arrivée). */
	FVector GetLocation(float Now) const
	{
		const float Alpha = Duration > 0.f ? FMath::Clamp((Now - StartTime) / Duration, 0.f, 1.f) : 1.f;
		return FMath::Lerp(FVector(Start), FVector(End), FMath::SmoothStep(0.f, 1.f, Alpha));
	}

	bool IsFinished(float Now) const { return Now >= StartTime + Duration; }
};
