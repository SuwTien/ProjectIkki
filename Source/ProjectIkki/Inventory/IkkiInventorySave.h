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

	/** Ancienne classe choisie par bouton (C, B, S ou T) : lue une fois pour monter une armure de cette classe. La classe vient maintenant de l'armure. */
	UPROPERTY()
	FString AircraftClass;
};
