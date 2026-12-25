#pragma once

#include "CoreMinimal.h"

class APawn;
class UIkkiHealthComponent;

/**
 * Coups reçus par l'avion du joueur, pour les montrer à l'écran : compare la vie et le bouclier d'une image à l'autre.
 * Marche pareil seul et en ligne, puisqu'il ne lit que les valeurs déjà recopiées au joueur.
 */
class FIkkiHitFeedback
{
public:
	void Update(const APawn& ViewedPawn, const UIkkiHealthComponent& Health, float DeltaSeconds);

	/** 1 au moment du coup, puis descend jusqu'à 0. */
	float GetStrength() const { return Strength; }
	/** Points de vie et de bouclier perdus par les coups encore affichés. */
	float GetHealthPoints() const { return HealthPoints; }
	float GetShieldPoints() const { return ShieldPoints; }
	/** Part de vie qui descend doucement derrière la vraie, pour voir ce qu'on vient de perdre. */
	float GetTrailingRatio() const { return TrailingRatio; }

private:
	TWeakObjectPtr<const APawn> Pawn;
	bool bWasRestored = false;
	float LastHealth = 0.f;
	float LastShield = 0.f;
	float LastHullRatio = 1.f;
	float LastMaxHealth = 0.f;
	float Strength = 0.f;
	float HealthPoints = 0.f;
	float ShieldPoints = 0.f;
	float TrailingRatio = 0.f;
};
