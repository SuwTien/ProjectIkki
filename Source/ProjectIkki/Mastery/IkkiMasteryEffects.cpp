#include "Mastery/IkkiMasteryEffects.h"

#include "Data/IkkiBoostSettings.h"
#include "Data/IkkiRollSettings.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiLoadout.h"
#include "Mastery/IkkiMasteryCatalog.h"

namespace
{
	/** Bonus du pilote dans cette maîtrise ; rien si Mastery est nullptr. */
	FIkkiMasteryBonus GetPilotMasteryBonus(const UIkkiMasteryCatalog& Catalog, const FIkkiLoadout& Loadout, const FIkkiMasteryDefinition* Mastery)
	{
		return Mastery ? Catalog.GetBonus(*Mastery, Loadout.GetMasteryLevel(Mastery->Id)) : FIkkiMasteryBonus();
	}
}

void IkkiMasteryEffects::Improve(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, FIkkiSkillDefinition& Skill)
{
	const UIkkiMasteryCatalog& Catalog = *GameInstance.GetSubsystem<UIkkiMasteryCatalog>();
	const FIkkiMasteryBonus Bonus = GetPilotMasteryBonus(Catalog, Loadout, Catalog.FindForSkill(Skill.Id));
	Skill.Power += Bonus.Power;
	Skill.PowerPercent += Bonus.PowerPercent;
	Skill.MissileAttack += Bonus.Damage;
	Skill.Duration *= 1.f + Bonus.Duration / 100.f;
	Skill.Cooldown *= 1.f - Bonus.Cooldown / 100.f;
	Skill.FluxCost *= 1.f - Bonus.Flux / 100.f;
}

void IkkiMasteryEffects::Improve(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, FIkkiBoostSettings& Boost)
{
	const UIkkiMasteryCatalog& Catalog = *GameInstance.GetSubsystem<UIkkiMasteryCatalog>();
	const FIkkiMasteryBonus Bonus = GetPilotMasteryBonus(Catalog, Loadout, Catalog.FindForSource(EIkkiMasterySource::Boost));
	const float DurationFactor = 1.f + Bonus.Duration / 100.f;
	Boost.MaxReserve *= DurationFactor;
	// La réserve est plus grande et se remplit pourtant plus vite, de vide à pleine.
	Boost.RechargeRate *= DurationFactor / (1.f - Bonus.Cooldown / 100.f);
}

void IkkiMasteryEffects::Improve(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, FIkkiRollSettings& Roll)
{
	const UIkkiMasteryCatalog& Catalog = *GameInstance.GetSubsystem<UIkkiMasteryCatalog>();
	Roll.Cooldown *= 1.f - GetPilotMasteryBonus(Catalog, Loadout, Catalog.FindForSource(EIkkiMasterySource::Dodge)).Cooldown / 100.f;
}

float IkkiMasteryEffects::GetWeaponAttack(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout, const FIkkiItemDefinition* Weapon)
{
	const UIkkiMasteryCatalog& Catalog = *GameInstance.GetSubsystem<UIkkiMasteryCatalog>();
	return Weapon ? GetPilotMasteryBonus(Catalog, Loadout, Catalog.FindForWeapon(*Weapon)).Damage : 0.f;
}
