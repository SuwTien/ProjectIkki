#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiProgressionSave.generated.h"

/** Niveau et expérience d'une classe. */
USTRUCT()
struct FIkkiClassProgress
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Level = 1;

	/** Expérience gagnée depuis le début du niveau. */
	UPROPERTY()
	int32 Xp = 0;
};

/** Points placés pour un vaisseau, par stat (ordre de EIkkiStat). */
USTRUCT()
struct FIkkiStatAllocation
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<int32> Points;

	/** Points déjà repris avec ce vaisseau (le prix monte par paliers). */
	UPROPERTY()
	int32 Refunded = 0;
};

/** Progression enregistrée sur le PC : niveaux par classe (clé : lettre), points par vaisseau (clé : son id). */
UCLASS()
class PROJECTIKKI_API UIkkiProgressionSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FString, FIkkiClassProgress> Classes;

	UPROPERTY()
	TMap<FName, FIkkiStatAllocation> Allocations;
};
