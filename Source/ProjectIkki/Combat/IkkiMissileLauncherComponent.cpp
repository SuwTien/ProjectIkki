#include "Combat/IkkiMissileLauncherComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiMissile.h"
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
	FireVolley();
	// Les autres tirs suivent, à intervalle régulier (tac, tac) ; la Frénésie les multiplie.
	VolleysLeft = Settings.Shots * FMath::Max(1, UIkkiSkillComponent::GetBuffStats(GetOwner()).MissilesPerShot) - 1;
	VolleyDelayLeft = MissileVolleyInterval;
	CooldownLeft = Settings.Cooldown;
}

void UIkkiMissileLauncherComponent::FireVolley()
{
	for (int32 Round = 0; Round < Settings.Rounds && Ammo.TryUse(); ++Round)
	{
		// Côte à côte, centrés sous l'avion.
		LaunchMissile((Round - (Settings.Rounds - 1) * 0.5f) * MissileSpacing);
	}
}

void UIkkiMissileLauncherComponent::LaunchMissile(float SideOffset)
{
	const AActor* OwningActor = GetOwner();
	const FVector Forward = OwningActor->GetActorForwardVector();
	const FVector Start = OwningActor->GetActorLocation() + Forward * 350.f - OwningActor->GetActorUpVector() * 80.f
		+ OwningActor->GetActorRightVector() * SideOffset;

	// Attaque de l'arme, de l'avion et des buffs : dégâts en plus.
	FIkkiMissileSettings ShotSettings = Settings;
	ShotSettings.Damage = UIkkiSkillComponent::GetBuffStats(OwningActor).GetDamage(Settings.Damage, Settings.AttackBonus);

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.Instigator = Cast<APawn>(GetOwner());
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AIkkiMissile* Missile = GetWorld()->SpawnActor<AIkkiMissile>(Start, Forward.Rotation(), Params);
	if (!Missile)
	{
		return;
	}

	// Comme le canon : guidé seulement si la cible verrouillée est dans l'angle d'acquisition et à portée au moment du tir.
	const bool bGuided = CanGuideToLockedTarget();
	Missile->Launch(ShotSettings, bGuided ? Aim->GetLockedTarget() : nullptr, Forward);
}

bool UIkkiMissileLauncherComponent::CanGuideToLockedTarget() const
{
	return Aim.IsValid() && Aim->IsLockedTargetInAimWithin(Settings.Range, Settings.AimHalfAngle);
}
