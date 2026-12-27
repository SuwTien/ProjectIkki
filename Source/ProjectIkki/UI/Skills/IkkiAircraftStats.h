#pragma once

#include "CoreMinimal.h"

class APawn;

/** Fiche de l'avion pour la fenêtre des compétences : ses stats actuelles, équipement et buffs compris. */
namespace IkkiAircraftStats
{
	/** Plusieurs lignes : classe, niveau, vie, bouclier, vitesse, dégâts, portée, défense, évasion. */
	PROJECTIKKI_API FString Describe(const APawn* Pawn, const FString& Classes);
}
