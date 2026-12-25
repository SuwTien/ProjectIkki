#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiAircraftConditionSave.generated.h"

/** État de l'avion d'un personnage, enregistré sur le PC. */
UCLASS()
class PROJECTIKKI_API UIkkiAircraftConditionSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Part restante de chaque élément, de 0 à 1 (ordre de EIkkiSupply) ; absent = plein. */
	UPROPERTY()
	TArray<float> Ratios;
};
