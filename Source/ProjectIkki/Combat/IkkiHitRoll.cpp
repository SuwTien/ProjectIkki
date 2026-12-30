#include "Combat/IkkiHitRoll.h"

#include "GameFramework/Actor.h"
#include "Mobs/IkkiMobGuardComponent.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Même contre une très grosse évasion, un tir garde cette chance de toucher. */
	constexpr float HitRollMinChance = 0.1f;
}

float IkkiHitRoll::GetChance(float HitChance, const AActor& Target, const AActor* Shooter)
{
	const FIkkiLevelGapEffect Gap = UIkkiMobGuardComponent::GetLevelGapEffect(Target, Shooter);
	if (Gap.IsUntouchable())
	{
		return 0.f;
	}
	const float Accuracy = HitChance / 100.f;
	const float Evasion = UIkkiSkillComponent::GetBuffStats(&Target).EvasionChance + (UIkkiMobGuardComponent::GetEvasion(Target) + Gap.Evasion) / 100.f;
	return FMath::Clamp(Accuracy - Evasion, FMath::Clamp(Accuracy, 0.f, HitRollMinChance), 1.f);
}

float IkkiHitRoll::GetChanceAtDistance(float HitChance, float Distance, float Range, float LossPerRange)
{
	return HitChance - LossPerRange * FMath::Max(0.f, Distance / FMath::Max(1.f, Range) - 1.f);
}

bool IkkiHitRoll::Roll(float HitChance, const AActor& Target, const AActor* Shooter)
{
	return RollWithLuck(HitChance, Target, Shooter, FMath::FRand());
}

bool IkkiHitRoll::RollWithLuck(float HitChance, const AActor& Target, const AActor* Shooter, float Luck)
{
	return Luck < GetChance(HitChance, Target, Shooter);
}
