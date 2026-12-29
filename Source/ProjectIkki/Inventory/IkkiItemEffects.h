#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Progression/IkkiBonusStats.h"

struct FIkkiAimSettings;
struct FIkkiBoostSettings;
struct FIkkiCannonSettings;
struct FIkkiFlightSettings;
struct FIkkiMissileSettings;
struct FIkkiStatDefinition;

/** Ce que l'équipement monté change sur l'avion. Sans objet dans une case, la valeur de base reste. */
struct FIkkiLoadoutStats
{
	/** Dégâts d'une balle, si un canon est monté (sinon < 0). */
	float CannonDamage = -1.f;
	/** Dégâts d'un missile, si un missile est monté (sinon < 0). */
	float MissileDamage = -1.f;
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
	/** L'effet montré quand il n'y a la place que d'un (GetEffectText) ; sinon le premier. */
	bool bMain = false;
	/** Non vide : case d'un tableau, à la ligne Name et dans cette colonne (moteur : « Vitesse », « Angle »). */
	FString Column;
	/** Écrit tel quel à la place de Value, pour ce qui n'est pas un simple nombre (« 1 x 1 »). */
	FString Text;
	/** Le bonus (préfixe, suffixe, enchantement) qui s'écrit à côté de cette ligne ; absent = aucun. */
	TOptional<EIkkiBonusStat> BonusStat;

	PROJECTIKKI_API FString GetValueText() const;
};

/**
 * Seul endroit qui dit ce que fait la « Valeur » d'un objet, selon son type :
 * canon et missile = dégâts par munition (leurs autres stats : FIkkiWeaponStats), moteur = vitesse normale en km/h (ses autres stats : FIkkiEngineStats), électronique = radar, ses portées sont dans FIkkiRadarStats ;
 * sa Valeur (viseur, soins, bouclier) n'a pas encore d'effet. Un vaisseau n'a pas de Valeur : tout est dans sa fiche (UIkkiShipSheets).
 */
namespace IkkiItemEffects
{
	/** Ajoute l'effet d'un objet monté. */
	PROJECTIKKI_API void Apply(const FIkkiItemDefinition& Item, FIkkiLoadoutStats& Stats);

	/** Donne au canon ou au lance-missiles de l'avion toutes les stats de l'arme montée, dans les unités du moteur. */
	PROJECTIKKI_API void SetWeapon(const FIkkiItemDefinition& Item, FIkkiCannonSettings& Settings);
	PROJECTIKKI_API void SetWeapon(const FIkkiItemDefinition& Item, FIkkiMissileSettings& Settings);

	/**
	 * Après SetWeapon : ajoute à l'arme la cadence et la précision (en %) de l'avion et du pilote, et ses propres bonus
	 * (préfixe, suffixe, enchantements). Tout s'additionne. La réact (FireRate) enlève sa part du temps entre deux tirs : +50 = divisé par 2 ;
	 * FireRateStat donne son maximum (Stats.csv).
	 */
	PROJECTIKKI_API void AddWeaponBonuses(float FireRate, const FIkkiStatDefinition& FireRateStat, float Precision, const FIkkiBonusTotals& Weapon, FIkkiCannonSettings& Settings);
	PROJECTIKKI_API void AddWeaponBonuses(float FireRate, const FIkkiStatDefinition& FireRateStat, float Precision, const FIkkiBonusTotals& Weapon, FIkkiMissileSettings& Settings);

	/** Donne à l'avion les quatre vitesses, les quatre maniabilités et la durée du boost du moteur monté. */
	PROJECTIKKI_API void SetEngine(const FIkkiItemDefinition& Item, FIkkiFlightSettings& Flight, FIkkiBoostSettings& Boost);

	/** Donne à la visée de l'avion les deux portées du radar monté. */
	PROJECTIKKI_API void SetRadar(const FIkkiItemDefinition& Item, FIkkiAimSettings& Aim);

	/** Après SetRadar : le bonus de portée des pièces (en %) allonge les deux. */
	PROJECTIKKI_API void AddRadarBonus(float RangePercent, FIkkiAimSettings& Aim);

	/**
	 * Effets chiffrés d'une pièce, dans l'ordre de la fiche ; vide pour un matériau, un vaisseau ou une pièce sans effet encore.
	 */
	PROJECTIKKI_API TArray<FIkkiItemEffect> GetEffects(const FIkkiItemDefinition& Item);

	/** L'effet que ce bonus améliore, parmi ceux d'une fiche ; nullptr si aucun. */
	PROJECTIKKI_API const FIkkiItemEffect* FindImproved(const TArray<FIkkiItemEffect>& Effects, EIkkiBonusStat Stat);

	/** Effet principal en une ligne (« Vitesse 110 % »), ou une phrase s'il n'y a rien à chiffrer. */
	PROJECTIKKI_API FString GetEffectText(const FIkkiItemDefinition& Item);
}
