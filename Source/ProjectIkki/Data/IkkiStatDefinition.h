#pragma once

#include "CoreMinimal.h"

/** Les huit stats où le pilote place ses points (Data/Stats.csv), aussi colonnes des fiches d'avion (Data/Fiches.csv, même ordre). */
enum class EIkkiStat : uint8
{
	/** +% de dégâts (canon et missiles). */
	Attack,
	/** +% de chances de toucher (étape combat ; sans effet pour l'instant). */
	Precision,
	/** Réact, en % de temps en moins entre deux tirs : 50 = divisé par 2 (canon et missiles) ; écrite « -50 % » à l'écran. */
	FireRate,
	/** % de chances qu'un tir ennemi rate. */
	Evasion,
	/** -% de dégâts reçus. */
	Defense,
	/** Points de vie. */
	Health,
	/** Points de bouclier. */
	Shield,
	/** Taille de la jauge de Flux, que les compétences consomment. */
	Flux,
	Count
};

inline constexpr int32 IkkiStatCount = static_cast<int32>(EIkkiStat::Count);

/** Une stat à points : son nom et ce que donne un point, avant le coefficient de l'avion. */
struct FIkkiStatDefinition
{
	FString Name;
	float ValuePerPoint = 0.f;
	/** Unité affichée (« % » ou vide). */
	FString Unit;
	/** Remarque affichée à côté de la stat (« effet à venir »), souvent vide. */
	FString Note;
	/** Plafond du total en vol : avion, points, enchantements et compétences ensemble (0 = aucun). */
	float Maximum = 0.f;

	/** -1 = s'écrit avec un moins alors que c'est un bonus (réact : -50 % de temps entre deux tirs). La valeur, elle, reste positive partout. */
	float ShownSign = 1.f;

	/** Présentation dans l'onglet Niveau et stats : image de Data/Icones, sa couleur, et à quoi sert la stat. */
	FName Icon;
	FLinearColor Color = FLinearColor::White;
	FString Description;

	float Limit(float Total) const { return Maximum > 0.f ? FMath::Min(Total, Maximum) : Total; }
};

/** Prix pour reprendre un point placé (ligne de Data/Reprise.csv) : des crédits ou un objet du jeu. */
struct FIkkiRefundCost
{
	/** None = crédits ; sinon l'id d'un objet (matériau...) retiré du sac. */
	FName ItemId;
	int32 Quantity = 0;
};
