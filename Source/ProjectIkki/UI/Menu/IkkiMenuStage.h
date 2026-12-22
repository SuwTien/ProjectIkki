#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IkkiMenuStage.generated.h"

class ACameraActor;
class APlayerController;

/**
 * Décor du menu : une caméra fixe dans le ciel au-dessus du terrain et, devant elle, ce qui est exposé :
 * le vaisseau (hangar) ou un personnage (accueil), un à la fois.
 */
UCLASS()
class PROJECTIKKI_API UIkkiMenuStage : public UObject
{
	GENERATED_BODY()

public:
	/** Pose la caméra du menu et y place la vue du joueur. */
	void Open(APlayerController* Controller);

	void ShowShip();

	/** Personnage de cette apparence (Id de Personnages.csv). */
	void ShowCharacter(FName LookId);

	void Clear();

private:
	/** Place à cette distance (cm) devant la caméra ; Yaw = cap ajouté à celui de la caméra. */
	static FTransform GetSpot(const ACameraActor& View, float Distance, float Yaw);

	TWeakObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<AActor> Shown;
};
