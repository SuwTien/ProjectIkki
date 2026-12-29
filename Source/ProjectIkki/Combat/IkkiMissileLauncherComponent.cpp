#include "Combat/IkkiMissileLauncherComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiBombingComponent.h"
#include "Combat/IkkiMissile.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Temps entre deux tirs d'un même appui (arme à plusieurs tirs, Frénésie), en s. */
	constexpr float MissileVolleyInterval = 0.5f;
	/** Écart entre les missiles d'un même tir, en cm. */
	constexpr float MissileSpacing = 200.f;
}

UIkkiMissileLauncherComponent::UIkkiMissileLauncherComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiMissileLauncherComponent::BeginPlay()
{
	Super::BeginPlay();
	Aim = GetOwner()->FindComponentByClass<UIkkiAimComponent>();
}

void UIkkiMissileLauncherComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	CooldownLeft = FMath::Max(0.f, CooldownLeft - DeltaTime);
	if (VolleysLeft > 0)
	{
		VolleyDelayLeft -= DeltaTime;
		if (VolleyDelayLeft <= 0.f)
		{
			FireVolley();
			--VolleysLeft;
			VolleyDelayLeft = MissileVolleyInterval;
		}
	}
}

void UIkkiMissileLauncherComponent::Fire()
{
	if (CooldownLeft > 0.f || Ammo.IsEmpty())
	{
		return;
	}
	if (!FireVolley())
	{
		return; // Pas de cible à viser : ni munition ni recharge perdues.
	}
	// Les autres tirs suivent, à intervalle régulier (tac, tac) ; la Frénésie les multiplie.
	VolleysLeft = Settings.Shots * FMath::Max(1, UIkkiSkillComponent::GetBuffStats(GetOwner()).MissilesPerShot) - 1;
	VolleyDelayLeft = MissileVolleyInterval;
	CooldownLeft = Settings.Cooldown;
}

bool UIkkiMissileLauncherComponent::FireVolley()
{
	if (IsMissingTarget())
	{
		return false;
	}
	// Bombardement actif : seules les munitions de l'arme sortent de la réserve, celles de la compétence sont en plus.
	UIkkiBombingComponent* Bombing = GetOwner()->FindComponentByClass<UIkkiBombingComponent>();
	if (Bombing && !Ammo.IsEmpty() && Bombing->TryFire())
	{
		for (int32 Round = 0; Round < Settings.Rounds && Ammo.TryUse(); ++Round)
		{
		}
		return true;
	}
	for (int32 Round = 0; Round < Settings.Rounds && Ammo.TryUse(); ++Round)
	{
		// Côte à côte, centrés sous l'avion.
		LaunchMissile((Round - (Settings.Rounds - 1) * 0.5f) * MissileSpacing);
	}
	return true;
}

FVector UIkkiMissileLauncherComponent::GetLaunchPoint(const FTransform& Pose, float SideOffset)
{
	return Pose.GetLocation() + Pose.GetUnitAxis(EAxis::X) * 350.f - Pose.GetUnitAxis(EAxis::Z) * 80.f + Pose.GetUnitAxis(EAxis::Y) * SideOffset;
}

void UIkkiMissileLauncherComponent::LaunchMissile(float SideOffset)
{
	APawn* OwningActor = Cast<APawn>(GetOwner());
	if (!OwningActor)
	{
		return;
	}
	const FVector Start = GetLaunchPoint(OwningActor->GetActorTransform(), SideOffset);

	// Attaque de l'arme, de l'avion et des buffs : dégâts en plus.
	FIkkiMissileSettings ShotSettings = Settings;
	ShotSettings.Damage = UIkkiSkillComponent::GetBuffStats(OwningActor).GetDamage(Settings.Damage, Settings.AttackBonus);
	if (ShotSettings.TurnRate > 0.f)
	{
		ShotSettings.BlastRadius = 0.f; // Missile guidé (Bombardier compris) : un impact normal sur sa cible ; son explosion sert aux bombardements.
	}

	// Comme le canon : la cible verrouillée ne compte que si elle est dans l'angle d'acquisition et à portée au moment du tir.
	UIkkiTargetableComponent* Target = CanGuideToLockedTarget() ? Aim->GetLockedTarget() : nullptr;
	FVector Direction = OwningActor->GetActorForwardVector();
	if (Target && ShotSettings.TurnRate <= 0.f)
	{
		// Non guidé : droit vers l'endroit où est la cible, sans anticiper (Ced). Même direction pour tous les missiles du tir, côte à côte.
		Direction = Target->GetTargetLocation() - GetLaunchPoint(OwningActor->GetActorTransform(), 0.f);
	}
	AIkkiMissile::Spawn(*OwningActor, Start, Direction, ShotSettings, Target);
}

bool UIkkiMissileLauncherComponent::CanGuideToLockedTarget() const
{
	return Aim.IsValid() && Aim->IsLockedTargetInAimWithin(FMath::Min(Settings.Range, Aim->Settings.MissileRange), Settings.AimHalfAngle);
}

bool UIkkiMissileLauncherComponent::IsMissingTarget() const
{
	if (Settings.TurnRate > 0.f || CanGuideToLockedTarget())
	{
		return false;
	}
	const UIkkiBombingComponent* Bombing = GetOwner()->FindComponentByClass<UIkkiBombingComponent>();
	return !Bombing || !Bombing->IsActive();
}
