#pragma once

#include "CoreMinimal.h"
#include "IkkiMasteryLevel.generated.h"

/** Niveau d'une maîtrise du pilote, tel qu'envoyé au serveur avec l'équipement. */
USTRUCT()
struct FIkkiMasteryLevel
{
	GENERATED_BODY()

	UPROPERTY()
	FName Id;

	UPROPERTY()
	int32 Level = 0;
};

/** XP gagnée dans une maîtrise, du serveur vers le pilote. */
USTRUCT()
struct FIkkiMasteryGain
{
	GENERATED_BODY()

	UPROPERTY()
	FName Id;

	UPROPERTY()
	float Xp = 0.f;
};
