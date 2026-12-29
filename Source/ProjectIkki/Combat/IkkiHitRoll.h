#pragma once

#include "CoreMinimal.h"

class AActor;

/** Seul endroit qui tire au sort si une balle ou un missile d'un joueur touche. Le tonneau n'est pas ici : il ne concerne que les missiles. */
namespace IkkiHitRoll
{
	/** Chance de toucher (0 à 1) : HitChance (arme + précision du tireur, en %) moins l'évasion de la cible ; jamais sous 10 %, sauf si HitChance y est déjà (cible trop loin). */
	PROJECTIKKI_API float GetChance(float HitChance, const AActor& Target);

	/**
	 * HitChance (en %) à cette distance : entière jusqu'à Range, puis LossPerRange points de moins pour chaque Range parcouru en plus.
	 * Une précision au-dessus de 100 % n'est pas perdue : elle fait toucher plus loin (Ced). 0 ou moins = trop loin.
	 */
	PROJECTIKKI_API float GetChanceAtDistance(float HitChance, float Distance, float Range, float LossPerRange);

	/** Un tirage : vrai si le tir touche. */
	PROJECTIKKI_API bool Roll(float HitChance, const AActor& Target);

	/** Pareil avec un tirage déjà fait (Luck, de 0 à 1), partagé par toutes les machines pour qu'elles voient le même résultat. */
	PROJECTIKKI_API bool RollWithLuck(float HitChance, const AActor& Target, float Luck);
}
