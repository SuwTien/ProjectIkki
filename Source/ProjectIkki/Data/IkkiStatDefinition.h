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
