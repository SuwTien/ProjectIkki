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
	MultiMissile,
	/** GROUPE : lance d'un coup les compétences de la colonne Groupe (« ATTAQUE+DEFENSE+EVASION »), à leur rang ;
	 *  Durée, si elle est remplie, remplace la leur. Un seul coût en Flux et une seule recharge, ceux du groupe. */
	Group
};

/** Qui une compétence peut viser (colonne Cible). Sans cible choisie, elle va toujours sur soi. */
enum class EIkkiSkillTarget : uint8
{
	/** SOI, ou case vide : lancée tout de suite sur soi. */
	Self,
	/** MEMBRE : soi ou un membre de sa formation, à toute distance sur la même map. */
	Member,
	/** JOUEUR : soi, un membre de sa formation, ou n'importe quel joueur assez proche. */
	Player
};

/** Une compétence, telle que décrite par une ligne de Data/Competences.csv. */
struct FIkkiSkillDefinition
{
	FName Id;
	/** Niveau d'avion qu'il faut pour acheter ce rang (colonne Niveau ; une ligne par rang dans le tableau). */
	int32 Level = 1;
	/** Rang : 1, 2, 3… dans l'ordre des niveaux de ses lignes (calculé à la lecture, pas dans le tableau). */
	int32 Rank = 1;
	FString Name;
	/** Classes qui peuvent l'utiliser : une ou plusieurs lettres (« T », « CBS »), * pour toutes, ou - pour aucune
	 *  (brique lancée seulement par un groupe ou, plus tard, un objet : absente de la fenêtre et de la barre). */
	FString AircraftClasses = TEXT("*");
	EIkkiSkillEffect Effect = EIkkiSkillEffect::None;
	EIkkiSkillTarget Target = EIkkiSkillTarget::Self;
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
	/** GROUPE : ids des compétences lancées ensemble (colonne Groupe, séparés par « + »), chacune au rang acheté. */
	TArray<FName> GroupParts;
	/** Prix de ce rang en crédits (colonne Prix). Le rang s'achète quand l'avion a atteint son Niveau. */
	int32 Price = 0;
	/** Rang donné d'office (colonne Offert = OUI). */
	bool bFree = false;
	/** Image de l'icône : Data/Icones/<Icon>.png (colonne Icone ; vide = initiales). */
	FName Icon;
	/** Lettres écrites sur l'icône (colonne Lettres ; vide = initiales du nom, « - » = aucune). */
	FString Letters;

	bool FitsClass(const FString& ShipClasses) const { return IkkiClassListFits(AircraftClasses, ShipClasses); }
	/** Vrai si l'effet dure (buff) ; faux s'il est immédiat (réparation). */
	bool IsBuff() const { return Effect != EIkkiSkillEffect::Repair && Effect != EIkkiSkillEffect::None; }
};
