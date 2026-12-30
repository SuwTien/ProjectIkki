#include "Combat/IkkiBlast.h"

#include "Combat/IkkiExplosion.h"
#include "Combat/IkkiHitRoll.h"
#include "Combat/IkkiMissileHitComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/World.h"
#include "Flight/IkkiRollComponent.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"

namespace
{
	/** Part des dégâts qui reste au bord du rayon (tous les dégâts au centre). */
	constexpr float BlastEdgeDamageFactor = 0.7f;
}

bool IkkiBlast::IsEnemy(const AActor* Shooter, const UIkkiTargetableComponent& Target)
{
	if (!Target.IsAvailable() || Target.GetOwner() == Shooter)
	{
		return false;
	}
	const APawn* ShooterPawn = Cast<APawn>(Shooter);
	const APawn* TargetPawn = Cast<APawn>(Target.GetOwner());
	return !ShooterPawn || !TargetPawn
		|| !IkkiFormations::AreTogether(ShooterPawn->GetPlayerState<AIkkiPlayerState>(), TargetPawn->GetPlayerState<AIkkiPlayerState>());
}

bool IkkiBlast::IsDodging(const UIkkiTargetableComponent& Target)
{
	const UIkkiRollComponent* Roll = Target.GetOwner()->FindComponentByClass<UIkkiRollComponent>();
	return Roll && Roll->IsRolling();
}

bool IkkiBlast::DodgesMissile(const UIkkiTargetableComponent& Target)
{
	if (!IsDodging(Target))
	{
		return false;
	}
	Target.GetOwner()->FindComponentByClass<UIkkiRollComponent>()->NotifyMissileDodged();
	return true;
}

void IkkiBlast::Explode(UWorld& World, const FVector& Center, const FIkkiBlast& Blast)
{
	AIkkiExplosion::Show(World, Center, Blast.Radius);

	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(&World, Targets);
	for (const UIkkiTargetableComponent* Target : Targets)
	{
		const float Distance = FVector::Dist(Target->GetTargetLocation(), Center);
		if (Distance > Blast.Radius || !IsEnemy(Blast.Shooter, *Target) || IsDodging(*Target)
			|| !IkkiHitRoll::Roll(Blast.HitChance, *Target->GetOwner(), Blast.Shooter))
		{
			continue;
		}
		UIkkiMissileHitComponent::ApplyHit(*Target->GetOwner(), Blast.Damage * FMath::Lerp(1.f, BlastEdgeDamageFactor, Distance / Blast.Radius), Blast.Shooter, Blast.Source);
	}
}
