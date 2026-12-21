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

	/** Nombre d'objets par case du sac (absent dans les anciennes sauvegardes = 1). */
	UPROPERTY()
	TArray<int32> BagCounts;

	UPROPERTY()
	TArray<FName> Equipped;

	/** Crédits ; -1 = ancienne sauvegarde sans crédits (on donne ceux de départ). */
	UPROPERTY()
	int32 Credits = -1;

	/** Ancienne classe choisie par bouton (C, B, S ou T) : lue une fois pour monter une armure de cette classe. La classe vient maintenant de l'armure. */
	UPROPERTY()
	FString AircraftClass;
};
