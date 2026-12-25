#pragma once

#include "CoreMinimal.h"
#include "IkkiFormationMembership.generated.h"

/** La place d'un joueur dans une formation. Le chef est le membre qui a le plus petit rang. */
USTRUCT()
struct FIkkiFormationMembership
{
	GENERATED_BODY()

	/** Numéro de la formation ; 0 = aucune. */
	UPROPERTY()
	int32 Id = 0;

	UPROPERTY()
	int32 Rank = 0;

	/** Un mot de passe est demandé pour entrer. */
	UPROPERTY()
	bool bLocked = false;

	/** Connu du serveur seulement. Chaque membre le porte : il reste si le chef part. */
	UPROPERTY(NotReplicated)
	FString Password;
};
