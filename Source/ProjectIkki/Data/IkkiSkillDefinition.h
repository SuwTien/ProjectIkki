#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"

/** Brique de compétence programmée (colonne Effet de Data/Competences.csv). Une brique sert à plusieurs compétences. */
enum class EIkkiSkillEffect : uint8
{
	None,
	/** REPARATION : rend Puissance points de vie, tout de suite. */
	Repair,
	/** ATTAQUE : +Puissance % de dégâts (canon et missiles) pendant Durée. */
	AttackBuff,
	/** DEFENSE : -Puissance % de dégâts reçus pendant Durée. */
	DefenseBuff,
	/** EVASION : Puissance % de chances qu'un tir ennemi rate pendant Durée. */
	EvasionBuff,
	/** BOUCLIER : absorbe Puissance points de dégâts pendant Durée. */
	Shield,
	/** MISSILES : Puissance salves par tir, à une demi-seconde d'écart, pendant Durée (2 = tac, tac). */
	MultiMissile
};

/** Une compétence, telle que décrite par une ligne de Data/Competences.csv. */
struct FIkkiSkillDefinition
{
	FName Id;
	/** Niveau de classe à partir duquel cette ligne s'applique : la compétence monte avec la classe (une ligne par rang dans le tableau). */
	int32 Level = 1;
	FString Name;
	/** Classes qui peuvent l'utiliser : une ou plusieurs lettres (« T », « CBS »), ou * pour toutes. */
	FString AircraftClasses = TEXT("*");
	EIkkiSkillEffect Effect = EIkkiSkillEffect::None;
	/** Points de vie rendus, ou pourcentage du buff, selon l'effet. */
	float Power = 0.f;
	/** Durée du buff, en s (0 pour un effet immédiat). */
	float Duration = 0.f;
	/** Temps avant de pouvoir la relancer, en s. */
	float Cooldown = 10.f;
	/** Couleur de l'icône provisoire. */
	FLinearColor Color = FLinearColor::White;
	FString Description;
	/** Flux consommé à chaque lancement (colonne Flux). */
	float FluxCost = 0.f;

	bool FitsClass(TCHAR Class) const { return IkkiClassListFits(AircraftClasses, Class); }
	/** Vrai si l'effet dure (buff) ; faux s'il est immédiat (réparation). */
	bool IsBuff() const { return Effect != EIkkiSkillEffect::Repair && Effect != EIkkiSkillEffect::None; }
};
