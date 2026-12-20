#pragma once

#include "CoreMinimal.h"

class AActor;

/** Règles réseau partagées. Ne pas les réécrire ailleurs. */
namespace IkkiNet
{
	/**
	 * Vrai si cette machine fait voler cet avion elle-même : c'est le sien (joueur local).
	 * Faux pour les avions des autres joueurs : ils suivent les positions reçues.
	 */
	PROJECTIKKI_API bool IsLocallySimulated(const AActor* Actor);
}
