#include "Combat/IkkiHitRoll.h"

#include "GameFramework/Actor.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Même contre une très grosse évasion, un tir garde cette chance de toucher. */
	constexpr float HitRollMinChance = 0.1f;
}

float IkkiHitRoll::GetChance(float HitChance, const AActor& Target)
{
	return FMath::Clamp(HitChance / 100.f - UIkkiSkillComponent::GetBuffStats(&Target).EvasionChance, HitRollMinChance, 1.f);
}

bool IkkiHitRoll::Roll(float HitChance, const AActor& Target)
{
	return FMath::FRand() < GetChance(HitChance, Target);
}
