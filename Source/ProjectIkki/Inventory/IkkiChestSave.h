#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiChestSave.generated.h"

/** Coffre commun enregistré sur le PC, case par case (vide = None). */
UCLASS()
class PROJECTIKKI_API UIkkiChestSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FName> Items;

	UPROPERTY()
	TArray<int32> Counts;
};
