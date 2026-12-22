#pragma once

#include "CoreMinimal.h"

/** Stats où l'on place ses points (lignes de Data/Stats.csv, dans cet ordre). */
enum class EIkkiStat : uint8
{
	/** +% de dégâts (canon et missiles). */
	Attack,
	/** -% de dégâts reçus. */
	Defense,
	/** % de chances qu'un tir ennemi rate. */
	Evasion,
	/** Points de vie en plus. */
	Health,
	/** Taille de la jauge de Flux, que les compétences consomment (A0 = jauge de départ). */
	Flux,
	Count
};

inline constexpr int32 IkkiStatCount = static_cast<int32>(EIkkiStat::Count);

/** Une stat : son nom, et sa valeur avec 0 point et avec le maximum de points (le jeu calcule entre les deux). */
struct FIkkiStatDefinition
{
	FString Name;
	float ValueAtZero = 0.f;
	float ValueAtMax = 0.f;
	/** Unité affichée (« % » ou « PV »). */
	FString Unit;
};

/** Prix pour reprendre un point placé (ligne de Data/Reprise.csv) : des crédits ou un objet du jeu. */
struct FIkkiRefundCost
{
	/** None = crédits ; sinon l'id d'un objet (matériau...) retiré du sac. */
	FName ItemId;
	int32 Quantity = 0;
};
