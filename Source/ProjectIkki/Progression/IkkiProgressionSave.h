#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiProgressionSave.generated.h"

/** Niveau et expérience (du pilote ; avant le 27/12/2026, d'une classe : le nom est gardé pour relire ces sauvegardes). */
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

/** Points placés, par stat (ordre de EIkkiStat). */
USTRUCT()
struct FIkkiStatAllocation
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<int32> Points;

	/** Points déjà repris (le prix monte par paliers). */
	UPROPERTY()
	int32 Refunded = 0;
};

/** Progression enregistrée sur le PC : le pilote a un seul niveau et une seule répartition, pour tous ses avions. */
UCLASS()
class PROJECTIKKI_API UIkkiProgressionSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Faux dans une sauvegarde d'avant le niveau unique : à convertir au chargement. */
	UPROPERTY()
	bool bHasPilot = false;

	UPROPERTY()
	FIkkiClassProgress Pilot;

	UPROPERTY()
	FIkkiStatAllocation PilotPoints;

	/** Anciens niveaux par classe (clé : lettre), lus une fois pour la conversion. */
	UPROPERTY()
	TMap<FString, FIkkiClassProgress> Classes;
};
