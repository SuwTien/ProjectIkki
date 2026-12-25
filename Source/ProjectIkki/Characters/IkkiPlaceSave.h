#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiPlaceSave.generated.h"

/** Où un personnage a quitté le jeu : zone (index de IkkiZones, ou la ville), position et cap. */
UCLASS()
class PROJECTIKKI_API UIkkiPlaceSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Index de IkkiZones, ou IkkiZones::Town. */
	UPROPERTY()
	int32 Zone = -1;

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	/** Cap de l'avion, ou de la vue en ville, en degrés. */
	UPROPERTY()
	float Yaw = 0.f;
};
