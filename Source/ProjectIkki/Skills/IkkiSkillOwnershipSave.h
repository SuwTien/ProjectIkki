#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiSkillOwnershipSave.generated.h"

/** Rangs achetés : id de compétence -> rang (1, 2, 3…). */
USTRUCT()
struct FIkkiOwnedSkills
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, int32> Ranks;
};

/** Compétences achetées, gardées sur le PC. Clé « * » : pour tous les avions ; une lettre : achat d'avant l'étape 35, fait pour une seule classe. */
UCLASS()
class PROJECTIKKI_API UIkkiSkillOwnershipSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FString, FIkkiOwnedSkills> Classes;
};
