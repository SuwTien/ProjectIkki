#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiRosterSave.generated.h"

/** Un personnage du joueur. Son numéro désigne ses sauvegardes (voir UIkkiCharacterRoster). */
USTRUCT()
struct FIkkiCharacter
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Id = 0;

	UPROPERTY()
	FString Name;

	/** Apparence (Id de Personnages.csv), choisie à la création pour toujours. */
	UPROPERTY()
	FName LookId;
};

/** Personnages gardés sur le PC, et le dernier choisi. */
UCLASS()
class PROJECTIKKI_API UIkkiRosterSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FIkkiCharacter> Characters;

	/** Numéro du dernier personnage choisi ; -1 = aucun. */
	UPROPERTY()
	int32 ActiveId = INDEX_NONE;

	/** Numéro du prochain personnage créé ; un numéro ne sert qu'une fois. */
	UPROPERTY()
	int32 NextId = 0;
};
