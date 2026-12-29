#pragma once

#include "CoreMinimal.h"

/**
 * Les stats d'une arme telles qu'écrites dans Canons.csv et Missiles.csv et sur sa fiche (m, km/h, s, degrés).
 * Les dégâts par munition sont la Valeur de l'objet. Passage aux unités du moteur : IkkiItemEffects::SetWeapon.
 */
struct FIkkiWeaponStats
{
	/** Tirs à chaque appui, et munitions à chaque tir (« 1 x 2 »). */
	int32 Shots = 1;
	int32 Rounds = 1;
	/** Probabilité de toucher, en %, avant la précision du pilote et l'évasion de la cible. */
	float HitChance = 100.f;
	/** Portée (canon) ou portée de poursuite (missile), en m. */
	float Range = 400.f;
	/** Écart maximal entre la cible et le centre de l'écran au moment du tir, en degrés : visée (canon) ou acquisition (missile). */
	float Angle = 4.f;

	/** Canon : tirs par seconde. */
	float FireRate = 10.f;

	/** Missile : temps de recharge en s, vitesse en km/h, braquage maximal en degrés par seconde (0 = non guidé). */
	float Reload = 1.5f;
	float Speed = 576.f;
	float TurnRate = 180.f;
	/** Missile : rayon d'explosion en m (0 = aucun). Non guidé : explose seul près d'un ennemi. Guidé : ne sert qu'en bombardement. */
	float BlastRadius = 0.f;
};
