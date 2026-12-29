#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"

/**
 * Fiche d'un avion (ligne de Data/Fiches.csv) : ce qu'il vaut sans aucun point, et combien il fait rapporter
 * chaque point du pilote. Les valeurs par défaut servent à un vaisseau sans fiche.
 */
struct FIkkiShipSheet
{
	/** Valeur de l'avion seul, par stat (ordre de EIkkiStat) : %, sauf vie, bouclier et Flux en points. */
	float Base[IkkiStatCount] = { 0.f, 0.f, 0.f, 0.f, 0.f, 300.f, 60.f, 100.f };
	/** Multiplie ce que rapporte un point du pilote, par stat. */
	float Coefficient[IkkiStatCount] = { 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f };
	/** Flux regagné par seconde en vol. */
	float FluxRecharge = 5.f;
	/** Poids (100 = normal) : plus lourd, l'avion accélère et freine moins vite. */
	float Weight = 100.f;
	/** Vitesse en % de la normale ; s'ajoute au bonus du moteur. */
	float Speed = 100.f;
	/** Vitesse de virage en % de la normale. */
	float Handling = 100.f;
	/** +% sur les soins lancés. */
	float Healing = 0.f;
	/** Lourdeur du virage à l'écran (100 = normal, 200 = deux fois plus lent) : l'avion se penche et la caméra tourne plus doucement. Visuel seulement. */
	float Heaviness = 100.f;

	float GetBase(EIkkiStat Stat) const { return Base[static_cast<int32>(Stat)]; }
	float GetCoefficient(EIkkiStat Stat) const { return Coefficient[static_cast<int32>(Stat)]; }
};
