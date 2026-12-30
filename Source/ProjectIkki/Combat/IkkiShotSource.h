#pragma once

#include "CoreMinimal.h"
#include "IkkiShotSource.generated.h"

/** D'où vient un missile : un tir normal (SkillId vide), ou une salve de bombardement. Le missile le garde jusqu'à sa cible. */
USTRUCT()
struct FIkkiShotSource
{
	GENERATED_BODY()

	/** Bombardement qui l'a lancé. */
	UPROPERTY()
	FName SkillId;

	/** Numéro de la salve chez son tireur : le même sur toutes les machines, il recommence à 0 après 255. */
	UPROPERTY()
	uint8 Salvo = 0;
};
