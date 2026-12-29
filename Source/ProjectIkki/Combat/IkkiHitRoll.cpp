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
	const float Accuracy = HitChance / 100.f;
	return FMath::Clamp(Accuracy - UIkkiSkillComponent::GetBuffStats(&Target).EvasionChance, FMath::Clamp(Accuracy, 0.f, HitRollMinChance), 1.f);
}

float IkkiHitRoll::GetChanceAtDistance(float HitChance, float Distance, float Range, float LossPerRange)
{
	return HitChance - LossPerRange * FMath::Max(0.f, Distance / FMath::Max(1.f, Range) - 1.f);
}

bool IkkiHitRoll::Roll(float HitChance, const AActor& Target)
{
	return RollWithLuck(HitChance, Target, FMath::FRand());
}

bool IkkiHitRoll::RollWithLuck(float HitChance, const AActor& Target, float Luck)
{
	return Luck < GetChance(HitChance, Target);
}
