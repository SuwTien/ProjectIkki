#pragma once

#include "CoreMinimal.h"

/**
 * Les stats d'un moteur telles qu'écrites dans Moteurs.csv et sur sa fiche (km/h, degrés par seconde, s).
 * La vitesse normale est la Valeur de l'objet. Passage aux unités du moteur : IkkiItemEffects::SetEngine.
 */
struct FIkkiEngineStats
{
	/** Vitesses, en km/h : basse (S), haute (Z), boost (Espace). */
	float SlowSpeed = 90.f;
	float FastSpeed = 324.f;
	float BoostSpeed = 504.f;
	/** Maniabilité à chacune des quatre vitesses : virage maximal, en degrés par seconde. */
	float SlowTurn = 60.f;
	float NormalTurn = 70.f;
	float FastTurn = 45.f;
	float BoostTurn = 25.f;
	/** Durée du boost, réserve pleine, et temps pour la recharger entièrement, en s. */
	float BoostTime = 3.f;
	float BoostReload = 7.5f;
};
