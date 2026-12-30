#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/SIkkiStatBars.h"

class UGameInstance;

/**
 * Stats d'un objet pour SIkkiStatBars : un vaisseau (Data/Fiches.csv et points du pilote, sans pièces) comparé à celui
 * qu'on pilote, une pièce (IkkiItemEffects) comparée à celle qui est montée. Une barre pleine = la plus grande valeur du jeu dans cette stat.
 */
namespace IkkiStatComparison
{
	PROJECTIKKI_API FIkkiStatBarSheet Make(const UGameInstance* GameInstance, FName ItemId);
}
