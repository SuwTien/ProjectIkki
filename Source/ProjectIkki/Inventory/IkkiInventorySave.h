#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiInventorySave.generated.h"

/** Inventaire enregistré sur le PC (identifiants des objets, case par case ; vide = None). */
UCLASS()
class PROJECTIKKI_API UIkkiInventorySave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FName> Bag;

	UPROPERTY()
	TArray<FName> Equipped;

	/** Classe de l'avion (une lettre : C, B, S ou T). */
	UPROPERTY()
	FString AircraftClass;
};
