#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"

/** Ce que l'équipement monté change sur l'avion. Sans objet dans une case, la valeur de base reste. */
struct FIkkiLoadoutStats
{
	/** Multiplie les trois vitesses (moteur). */
	float SpeedFactor = 1.f;
	/** Points de vie ajoutés à ceux de base (blindage). */
	float BonusHealth = 0.f;
	/** Dégâts d'une balle, si un canon est monté (sinon < 0). */
	float CannonDamage = -1.f;
	/** Dégâts d'un missile, si un missile est monté (sinon < 0). */
	float MissileDamage = -1.f;
	/** Multiplie la portée de verrouillage (radar). */
	float RangeFactor = 1.f;
};

/**
 * Seul endroit qui dit ce que fait la « Valeur » d'un objet, selon son type :
 * canon et missile = dégâts, moteur = vitesse en % de la normale, blindage = points de vie en plus,
 * électronique du chasseur (radar) = portée de verrouillage en plus, en %. Les autres électroniques
 * (viseur, soins, bouclier) n'ont pas encore d'effet.
 */
namespace IkkiItemEffects
{
	/** Ajoute l'effet d'un objet monté. */
	PROJECTIKKI_API void Apply(const FIkkiItemDefinition& Item, FIkkiLoadoutStats& Stats);

	/** Effet en une ligne, pour les bulles d'aide (« Vitesse 110 % »). */
	PROJECTIKKI_API FString GetEffectText(const FIkkiItemDefinition& Item);
}
