#include "Skills/IkkiOwnedSkillSet.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiLoadout.h"
#include "Mastery/IkkiMasteryEffects.h"
#include "Skills/IkkiSkillCatalog.h"

void FIkkiOwnedSkillSet::Rebuild(const UGameInstance& GameInstance, const FIkkiLoadout& Loadout)
{
	Skills.Reset();
	const UIkkiSkillCatalog* Catalog = GameInstance.GetSubsystem<UIkkiSkillCatalog>();
	for (int32 Index = 0; Catalog && Index < Loadout.SkillIds.Num() && Loadout.SkillRanks.IsValidIndex(Index); ++Index)
	{
		const FIkkiSkillDefinition* Skill = Catalog->FindRank(Loadout.SkillIds[Index], Loadout.SkillRanks[Index]);
		if (Skill && Skill->FitsClass(Loadout.AircraftClasses))
		{
			IkkiMasteryEffects::Improve(GameInstance, Loadout, Skills.Add(Skill->Id, *Skill));
		}
	}
}
