#pragma once

#include "CoreMinimal.h"
#include "IkkiThrottle.generated.h"

/** Régime moteur demandé par le joueur : S = lent, rien = normal, Z = rapide. */
UENUM(BlueprintType)
enum class EIkkiThrottle : uint8
{
	Slow,
	Normal,
	Fast
};
