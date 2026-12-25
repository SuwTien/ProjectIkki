#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiZoneUnlockSave.generated.h"

/** Maps débloquées par un personnage, en plus de celles ouvertes à tous dès le départ. */
UCLASS()
class PROJECTIKKI_API UIkkiZoneUnlockSave : public USaveGame
{
	GENERATED_BODY()

public:
	/** Index de IkkiZones. */
	UPROPERTY()
	TSet<int32> Zones;
};
