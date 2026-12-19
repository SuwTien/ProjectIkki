#pragma once

#include "CoreMinimal.h"

/** Calculs d'orientation partagés. Ne pas les réécrire ailleurs. */
namespace IkkiFlightMath
{
	/**
	 * Roulis (en degrés, signé) à appliquer autour du nez pour remettre les ailes à plat,
	 * c'est-à-dire ramener le haut de l'avion vers le ciel.
	 * Renvoie 0 quand le nez est presque vertical (le « plat » n'y a pas de sens).
	 */
	PROJECTIKKI_API float GetRollToLevel(const FQuat& Orientation);

	/** Tourne une orientation autour de son propre nez, en degrés. */
	PROJECTIKKI_API FQuat RollAroundNose(const FQuat& Orientation, float Degrees);
}
