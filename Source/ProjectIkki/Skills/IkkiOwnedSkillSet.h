#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSkillDefinition.h"

class UGameInstance;
struct FIkkiLoadout;

/**
 * Compétences d'un avion telles qu'il les lance : au rang acheté, améliorées par les maîtrises du pilote.
 * Refait à chaque équipement reçu, pareil sur toutes les machines ; un pointeur rendu ne se garde pas au-delà.
 */
struct FIkkiOwnedSkillSet
{
	void Rebuild(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout);

	/** nullptr si elle n'est pas achetée, ou pas pour cet avion. */
	const FIkkiSkillDefinition* Find(FName SkillId) const { return Skills.Find(SkillId); }

private:
	TMap<FName, FIkkiSkillDefinition> Skills;
};
