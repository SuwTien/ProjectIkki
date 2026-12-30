#pragma once

#include "CoreMinimal.h"
#include "IkkiShotSource.generated.h"

/** D'où vient un missile : un tir normal (SkillId vide), une salve de bombardement ou des mines. Le missile le garde jusqu'à sa cible. */
USTRUCT()
struct FIkkiShotSource
{
	GENERATED_BODY()

	/** Bombardement ou mines qui l'ont lancé. */
	UPROPERTY()
	FName SkillId;

	/** Numéro de la salve chez son tireur : le même sur toutes les machines, il recommence à 0 après 255. */
	UPROPERTY()
	uint8 Salvo = 0;
};
