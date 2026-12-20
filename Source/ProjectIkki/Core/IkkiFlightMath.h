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

	/** Vrai si le segment From → To traverse le disque (centre, axe normal, rayon) : passage d'anneau ou de portail. */
	PROJECTIKKI_API bool SegmentCrossesDisc(const FVector& Center, const FVector& Axis, float Radius, const FVector& From, const FVector& To);

	/** Tourne une orientation autour de son propre nez, en degrés. */
	PROJECTIKKI_API FQuat RollAroundNose(const FQuat& Orientation, float Degrees);
}
