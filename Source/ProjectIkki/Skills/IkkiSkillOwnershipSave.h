#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiSkillOwnershipSave.generated.h"

/** Rangs achetés par une classe : id de compétence -> rang (niveau de la ligne). */
USTRUCT()
struct FIkkiOwnedSkills
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, int32> Ranks;
};

/** Compétences achetées, gardées sur le PC, par classe (clé : lettre). */
UCLASS()
class PROJECTIKKI_API UIkkiSkillOwnershipSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FString, FIkkiOwnedSkills> Classes;
};
