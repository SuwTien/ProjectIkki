#pragma once

#include "CoreMinimal.h"

/** Ce qui fait monter une maîtrise (colonne Source de Data/Maitrises.csv). Une unité rapporte la valeur de la colonne XP. */
enum class EIkkiMasterySource : uint8
{
	None,
	/** CANON : une balle qui touche un ennemi, avec un canon des classes de la colonne Classe. */
	CannonHit,
	/** MISSILE : un ennemi touché par un missile des classes de la colonne Classe (hors bombardement). */
	MissileHit,
	/** BOOST : une seconde de boost. */
	Boost,
	/** ESQUIVE : un tonneau qui fait rater au moins un missile. */
	Dodge,
	/** UTILISATION : une compétence de la colonne Competences lancée, seule ou par un groupe. */
	SkillUse,
	/** SALVE : une salve de bombardement qui touche au moins un ennemi. */
	BombingHit,
	/** ABSORBE : un point de dégâts absorbé par le bouclier de la compétence. */
	ShieldAbsorb,
	/** TOURELLE : une balle qui touche en mode tourelle. */
	TurretHit,
	/** SOIN : un point de vie ou de bouclier vraiment rendu. */
	Heal,
	/** MARCHE_ARRIERE : une seconde à reculer. */
	Reverse
};

/** Ce qu'une maîtrise apporte au niveau maximum. Tout s'additionne aux autres bonus. */
struct FIkkiMasteryBonus
{
	/** Points ajoutés à la Puissance de la compétence (« 20 % d'attaque » devient « 30 % »). */
	float Power = 0.f;
	/** % de Puissance en plus (soins, bouclier). */
	float PowerPercent = 0.f;
	/** % de dégâts en plus : de l'arme, ou des missiles pendant la compétence (Frénésie). */
	float Damage = 0.f;
	/** % de durée en plus. */
	float Duration = 0.f;
	/** % de temps de recharge en moins. */
	float Cooldown = 0.f;
	/** % de Flux en moins. */
	float Flux = 0.f;

	/** La part (0 à 1) de ce bonus, pour un niveau intermédiaire. */
	FIkkiMasteryBonus GetShare(float Share) const
	{
		return { Power * Share, PowerPercent * Share, Damage * Share, Duration * Share, Cooldown * Share, Flux * Share };
	}
};

/** Une maîtrise : une ligne de Data/Maitrises.csv. */
struct FIkkiMasteryDefinition
{
	FName Id;
	FString Name;
	EIkkiMasterySource Source = EIkkiMasterySource::None;
	/** Vaisseaux concernés (lettres, ou *). Pour une arme : les classes de l'arme, comme dans Canons.csv et Missiles.csv. */
	FString AircraftClasses = TEXT("*");
	/** Compétences qui la partagent (ids de Competences.csv). */
	TArray<FName> SkillIds;
	/** XP par unité de Source. */
	float Xp = 0.f;
	/** Ne monte qu'en combat (UIkkiCombatStateComponent). */
	bool bCombatOnly = false;
	FIkkiMasteryBonus AtMaximum;
	FName Icon;
	FString Letters;
	FLinearColor Color = FLinearColor::White;
	FString Description;
};
