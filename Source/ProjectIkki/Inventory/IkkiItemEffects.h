#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"

struct FIkkiCannonSettings;
struct FIkkiMissileSettings;

/** Ce que l'équipement monté change sur l'avion. Sans objet dans une case, la valeur de base reste. */
struct FIkkiLoadoutStats
{
	/** Multiplie les trois vitesses (moteur). */
	float SpeedFactor = 1.f;
	/** Dégâts d'une balle, si un canon est monté (sinon < 0). */
	float CannonDamage = -1.f;
	/** Dégâts d'un missile, si un missile est monté (sinon < 0). */
	float MissileDamage = -1.f;
	/** Multiplie la portée de verrouillage (radar). */
	float RangeFactor = 1.f;
};

/** Un effet chiffré d'un objet, pour l'affichage (« Vitesse 110 % »). */
struct FIkkiItemEffect
{
	FString Name;
	float Value = 0.f;
	/** Unité affichée (« % » ou vide). */
	FString Unit;
	/** Vrai pour un supplément, écrit avec son signe (« +45 % »). */
	bool bBonus = false;
	/** Vrai si un nombre plus petit est mieux (temps de recharge). */
	bool bLowerIsBetter = false;
	/** Écrit tel quel à la place de Value, pour ce qui n'est pas un simple nombre (« 1 x 1 »). */
	FString Text;

	PROJECTIKKI_API FString GetValueText() const;
};

/**
 * Seul endroit qui dit ce que fait la « Valeur » d'un objet, selon son type :
 * canon et missile = dégâts par munition (leurs autres stats : FIkkiWeaponStats), moteur = vitesse en % de la normale, électronique du chasseur (radar) = portée de verrouillage en plus, en %. Les autres électroniques
 * (viseur, soins, bouclier) n'ont pas encore d'effet. Un vaisseau n'a pas de Valeur : tout est dans sa fiche (UIkkiShipSheets).
 */
namespace IkkiItemEffects
{
	/** Ajoute l'effet d'un objet monté. */
	PROJECTIKKI_API void Apply(const FIkkiItemDefinition& Item, FIkkiLoadoutStats& Stats);

	/** Donne au canon ou au lance-missiles de l'avion toutes les stats de l'arme montée, dans les unités du moteur. */
	PROJECTIKKI_API void SetWeapon(const FIkkiItemDefinition& Item, FIkkiCannonSettings& Settings);
	PROJECTIKKI_API void SetWeapon(const FIkkiItemDefinition& Item, FIkkiMissileSettings& Settings);

	/**
	 * Effets chiffrés d'une pièce, dans l'ordre de la fiche ; vide pour un matériau, un vaisseau ou une pièce sans effet encore.
	 */
	PROJECTIKKI_API TArray<FIkkiItemEffect> GetEffects(const FIkkiItemDefinition& Item);

	/** Effet principal en une ligne (« Vitesse 110 % »), ou une phrase s'il n'y a rien à chiffrer. */
	PROJECTIKKI_API FString GetEffectText(const FIkkiItemDefinition& Item);
}
