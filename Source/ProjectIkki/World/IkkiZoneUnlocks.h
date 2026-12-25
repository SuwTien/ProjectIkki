#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiZoneUnlocks.generated.h"

/**
 * Maps ouvertes au personnage choisi : celles ouvertes dès le départ (colonne Ouverte de Data/Zones.csv),
 * et celles qu'il a débloquées (une sauvegarde par personnage).
 * Rien n'appelle encore Unlock : ce sera le rôle des missions.
 */
UCLASS()
class PROJECTIKKI_API UIkkiZoneUnlocks : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Zone : index de IkkiZones. */
	bool IsUnlocked(int32 Zone) const;

	void Unlock(int32 Zone);
};
