#pragma once

#include "CoreMinimal.h"

class UGameInstance;
struct FIkkiBoostSettings;
struct FIkkiItemDefinition;
struct FIkkiLoadout;
struct FIkkiRollSettings;
struct FIkkiSkillDefinition;

/**
 * Seul endroit qui dit ce que les maîtrises du pilote changent. Calculé à partir de l'équipement reçu du serveur
 * (FIkkiLoadout::Masteries) : toutes les machines trouvent la même chose.
 */
namespace IkkiMasteryEffects
{
	/** Puissance, durée, recharge et Flux d'une compétence. */
	void Improve(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, FIkkiSkillDefinition& Skill);

	/** Durée et recharge du boost. */
	void Improve(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, FIkkiBoostSettings& Boost);

	/** Recharge du tonneau. */
	void Improve(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, FIkkiRollSettings& Roll);

	/** Attaque en plus, en %, de cette arme (canon ou missile) ; 0 sans arme. */
	float GetWeaponAttack(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, const FIkkiItemDefinition* Weapon);
}
