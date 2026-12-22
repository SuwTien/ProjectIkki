#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IkkiMenuStage.generated.h"

class ACameraActor;
class AIkkiCharacterPreview;
class APlayerController;

/**
 * Décor du menu : une caméra fixe dans le ciel au-dessus du terrain et, devant elle, le personnage de l'accueil.
 */
UCLASS()
class PROJECTIKKI_API UIkkiMenuStage : public UObject
{
	GENERATED_BODY()

public:
	/** Pose la caméra du menu et y place la vue du joueur. */
	void Open(APlayerController* Controller);

	/** Personnage de cette apparence (Id de Personnages.csv). */
	void ShowCharacter(FName LookId);

	void Clear();

private:
	TWeakObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<AIkkiCharacterPreview> Shown;
};
