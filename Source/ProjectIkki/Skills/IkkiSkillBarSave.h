#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiSkillBarSave.generated.h"

/** Les cases de la barre de compétences d'une classe (identifiants ; vide = None). */
USTRUCT()
struct FIkkiSkillBarSlots
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> Slots;
};

/** Barres de compétences enregistrées sur le PC, une par classe (clé : lettre de la classe). */
UCLASS()
class PROJECTIKKI_API UIkkiSkillBarSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FString, FIkkiSkillBarSlots> Bars;
};
