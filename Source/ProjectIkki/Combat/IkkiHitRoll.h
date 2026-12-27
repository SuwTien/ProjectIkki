#pragma once

#include "CoreMinimal.h"

class AActor;

/** Seul endroit qui tire au sort si une balle ou un missile d'un joueur touche. Le tonneau n'est pas ici : il ne concerne que les missiles. */
namespace IkkiHitRoll
{
	/** Chance de toucher (0 à 1) : HitChance (arme + précision du tireur, en %) moins l'évasion de la cible ; jamais sous 10 %. */
	PROJECTIKKI_API float GetChance(float HitChance, const AActor& Target);

	/** Un tirage : vrai si le tir touche. */
	PROJECTIKKI_API bool Roll(float HitChance, const AActor& Target);
}
