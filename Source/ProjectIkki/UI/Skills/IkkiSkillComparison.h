#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/SIkkiStatBars.h"

class UGameInstance;
struct FIkkiSkillDefinition;

/** Stats d'un rang de compétence pour SIkkiStatBars, comparées au rang qu'on a. Une barre pleine = la plus grande valeur de ses rangs. */
namespace IkkiSkillComparison
{
	/** Seul endroit qui dit comment se lisent les colonnes de Data/Competences.csv selon l'effet, toujours dans le même ordre. */
	PROJECTIKKI_API TArray<FIkkiStatBar> MakeBars(const FIkkiSkillDefinition& Skill);

	/** Le rang montré, comparé à OwnedRank (0 = pas achetée) ; à droite, ce que donne le dernier rang. */
	PROJECTIKKI_API FIkkiStatBarSheet Make(const UGameInstance* GameInstance, const FIkkiSkillDefinition& Skill, int32 OwnedRank);
}
