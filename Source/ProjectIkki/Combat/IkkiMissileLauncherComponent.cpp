#include "Combat/IkkiMissileLauncherComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiMissile.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Temps entre deux salves de la Frénésie, en s. */
	constexpr float MissileVolleyInterval = 0.5f;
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
	// Frénésie : d'autres salves suivent, à intervalle régulier (tac, tac).
	VolleysLeft = FMath::Max(1, UIkkiSkillComponent::GetBuffStats(GetOwner()).MissilesPerShot) - 1;
	VolleyDelayLeft = MissileVolleyInterval;
	CooldownLeft = Settings.Cooldown;
}

void UIkkiMissileLauncherComponent::FireVolley()
{
	if (!Ammo.TryUse())
	{
		return; // Réserve vidée pendant une Frénésie.
	}
	const AActor* OwningActor = GetOwner();
	const FVector Forward = OwningActor->GetActorForwardVector();
	const FVector Start = OwningActor->GetActorLocation() + Forward * 350.f - OwningActor->GetActorUpVector() * 80.f;

	// Buff d'attaque : dégâts en plus.
	FIkkiMissileSettings ShotSettings = Settings;
	ShotSettings.Damage *= UIkkiSkillComponent::GetBuffStats(OwningActor).DamageFactor;

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.Instigator = Cast<APawn>(GetOwner());
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AIkkiMissile* Missile = GetWorld()->SpawnActor<AIkkiMissile>(Start, Forward.Rotation(), Params);
	if (!Missile)
	{
		return;
	}

	// Comme le canon : guidé seulement si la cible verrouillée est dans le cercle et à portée des missiles au moment du tir.
	const bool bGuided = CanGuideToLockedTarget();
	Missile->Launch(ShotSettings, bGuided ? Aim->GetLockedTarget() : nullptr, Forward);
}

bool UIkkiMissileLauncherComponent::CanGuideToLockedTarget() const
{
	return Aim.IsValid() && Aim->IsLockedTargetInAimWithin(Settings.Range);
}
