#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"

/** Brique de compétence programmée (colonne Effet de Data/Competences.csv). Une brique sert à plusieurs compétences. */
enum class EIkkiSkillEffect : uint8
{
	None,
	/** REPARATION : rend Puissance points de vie, tout de suite. */
	Repair,
	/** BOUCLIER_RENDU : rend Puissance points de bouclier à l'avion, tout de suite. */
	ShieldRepair,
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
	Group,

	/** VOLTE_FACE : demi-tour instantané. */
	HalfTurn,
	/** SAUT_ARRIERE : recule de Puissance mètres pendant Durée, puis repart en avant. */
	BackJump,

	/** BOMBES_SOL : tant qu'elle est active, chaque tir de missiles devient une salve vers le sol, toujours au même angle :
	 *  munitions de l'arme + Nombre, dégâts + Puissance % (UIkkiBombingComponent). La colonne Flux est un coût par seconde. */
	GroundBombs,
	/** BOMBES_AIR : pareil, tout droit devant l'avion. */
	AirBombs,
	/** MARCHE_ARRIERE : tant qu'elle est active, S fait reculer à la vitesse normale du moteur au lieu de ralentir ;
	 *  le boost fait toujours avancer (UIkkiFlightComponent). La colonne Flux est un coût par seconde. */
	Reverse,

	// Briques du tableau qui ne font encore rien en vol : leurs lignes sont marquées Bientot, donc pas en vente.
	/** TONNEAUX : tonneaux sans recharge tant qu'elle est active ; la colonne Flux est alors un coût par seconde. */
	FreeRolls,
	/** CADENCE : le canon tire Puissance % plus vite pendant Durée. */
	FireRateBuff,
	/** MINES : Nombre mines lâchées derrière, Puissance dégâts chacune. */
	Mines,
	/** TOURELLE : tant qu'elle est active, l'avion se fige et son canon tourne à 360° en suivant la cible, dégâts du canon + Puissance %
	 *  (UIkkiTurretComponent). La colonne Flux est un coût par seconde. */
	Turret,
	/** DOME : immobile (il peut tourner et tirer), Puissance % de dégâts en moins pour lui et sa formation à moins de Nombre mètres, pendant Durée ; un deuxième appui l'arrête. */
	Dome,
	/** PROVOCATION : les mobs à moins de Puissance mètres au lancement l'attaquent pendant Durée. */
	Taunt,
	/** FLUX_RENDU : rend Puissance de Flux, tout de suite. */
	FluxGift
};

/** Qui une compétence peut viser (colonne Cible). Sans cible choisie, elle va toujours sur soi. */
enum class EIkkiSkillTarget : uint8
{
	/** SOI, ou case vide : lancée tout de suite sur soi. */
	Self,
	/** MEMBRE : soi ou un membre de sa formation, à toute distance sur la même map. */
	Member,
	/** JOUEUR : soi, un membre de sa formation, ou n'importe quel joueur assez proche. */
	Player,
	/** FORMATION : soi et toute sa formation d'un coup, sans choisir, à toute distance sur la même map. */
	Formation
};

/** Une compétence, telle que décrite par une ligne de Data/Competences.csv. */
struct FIkkiSkillDefinition
{
	FName Id;
	/** Niveau du pilote qu'il faut pour acheter ce rang (colonne Niveau ; une ligne par rang dans le tableau). */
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
	/** % de Puissance en plus (maîtrise du pilote) : s'additionne aux autres, comme le bonus de soin de l'avion. */
	float PowerPercent = 0.f;
	/** % de dégâts en plus pour les missiles tant que le buff dure (maîtrise du pilote). */
	float MissileAttack = 0.f;
	/** Mines lancées d'un coup, rayon du dôme en mètres, ou munitions en plus de celles du missile monté pour un bombardement (colonne Nombre) ; 0 = sans objet. */
	int32 Count = 0;
	/** Précision en plus, en % (colonne Precision) ; 0 = sans objet. */
	float Precision = 0.f;
	/** Pénétration en plus, en % (colonne Penetration) : se retire de la défense de la cible ; 0 = sans objet. */
	float Pierce = 0.f;
	/** Durée du buff, en s (0 pour un effet immédiat). */
	float Duration = 0.f;
	/** Temps avant de pouvoir la relancer, en s. */
	float Cooldown = 10.f;
	/** Couleur de l'icône provisoire. */
	FLinearColor Color = FLinearColor::White;
	FString Description;
	/** Flux consommé à chaque lancement, ou par seconde si IsToggle (colonne Flux). */
	float FluxCost = 0.f;
	/** GROUPE : ids des compétences lancées ensemble (colonne Groupe, séparés par « + »), chacune au rang acheté. */
	TArray<FName> GroupParts;
	/** Prix de ce rang en crédits (colonne Prix). Le rang s'achète quand le pilote a atteint son Niveau. */
	int32 Price = 0;
	/** Rang donné d'office (colonne Offert = OUI). */
	bool bFree = false;
	/** Écrite dans le tableau mais pas encore codée en vol (colonne Bientot = OUI) : la boutique la montre sans la vendre. */
	bool bSoon = false;
	/** Image de l'icône : Data/Icones/<Icon>.png (colonne Icone ; vide = initiales). */
	FName Icon;
	/** Lettres écrites sur l'icône (colonne Lettres ; vide = initiales du nom, « - » = aucune). */
	FString Letters;

	/** Puissance avec ses % en plus ; OtherPercent = les autres bonus, à additionner. */
	float GetPower(float OtherPercent = 0.f) const { return Power * (1.f + (PowerPercent + OtherPercent) / 100.f); }
	bool FitsClass(const FString& ShipClasses) const { return IkkiClassListFits(AircraftClasses, ShipClasses); }
	/** Vrai si l'effet est un mouvement de l'avion, fait par la machine du pilote (UIkkiManeuverComponent). */
	bool IsManeuver() const { return Effect == EIkkiSkillEffect::HalfTurn || Effect == EIkkiSkillEffect::BackJump; }
	/** Vrai si elle change les tirs de missiles en salves (UIkkiBombingComponent). */
	bool IsBombing() const { return Effect == EIkkiSkillEffect::GroundBombs || Effect == EIkkiSkillEffect::AirBombs; }
	/** Vrai si on l'active et la désactive avec sa touche ; FluxCost est alors un coût par seconde. */
	bool IsToggle() const { return IsBombing() || Effect == EIkkiSkillEffect::Turret || Effect == EIkkiSkillEffect::FreeRolls || Effect == EIkkiSkillEffect::Reverse; }
	/** Vrai si elle rend de la vie ou du bouclier, tout de suite. */
	bool IsHeal() const { return Effect == EIkkiSkillEffect::Repair || Effect == EIkkiSkillEffect::ShieldRepair; }
	/** Vrai si tout son effet est donné au lancement : rien ne dure. */
	bool IsInstant() const { return IsHeal() || Effect == EIkkiSkillEffect::FluxGift || Effect == EIkkiSkillEffect::Mines; }
	/** Vrai si sa touche demande de choisir un joueur. */
	bool NeedsTargetChoice() const { return Target == EIkkiSkillTarget::Member || Target == EIkkiSkillTarget::Player; }
	/** Vrai si l'effet dure (buff) ; faux s'il est immédiat (réparation), un mouvement, ou s'il s'active et se désactive. */
	bool IsBuff() const { return !IsManeuver() && !IsToggle() && !IsInstant() && Effect != EIkkiSkillEffect::None; }
};
