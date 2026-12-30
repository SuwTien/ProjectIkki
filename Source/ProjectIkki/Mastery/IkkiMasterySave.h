#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiMasterySave.generated.h"

/** Où en est le pilote dans une maîtrise. */
USTRUCT()
struct FIkkiMasteryProgress
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Level = 0;

	/** XP gagnée depuis le début du niveau. */
	UPROPERTY()
	float Xp = 0.f;
};

/** Maîtrises d'un personnage, enregistrées sur le PC, par Id de Data/Maitrises.csv. */
UCLASS()
class PROJECTIKKI_API UIkkiMasterySave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FName, FIkkiMasteryProgress> Masteries;
};
