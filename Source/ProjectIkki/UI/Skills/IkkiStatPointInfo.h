#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"

class UGameInstance;
struct FIkkiInfoCard;

/** Remplit la fiche au survol d'une stat à points : ce que donnent les points du pilote dans l'avion qu'il pilote. */
namespace IkkiStatPointInfo
{
	TOptional<FIkkiInfoCard> Make(const UGameInstance& GameInstance, EIkkiStat Stat);
}
