#include "Combat/IkkiMissileLauncherComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiBombingComponent.h"
#include "Combat/IkkiMissile.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/World.h"
#include "Flight/IkkiLandingComponent.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Temps entre deux tirs d'un même appui (arme à plusieurs tirs, Frénésie), en s. Plus court s'il le faut pour finir avant la recharge. */
	constexpr float MaxMissileVolleyInterval = 0.5f;
	/** Écart entre les missiles d'un même tir, en cm. */
	constexpr float MissileSpacing = 200.f;
}

UIkkiMissileLauncherComponent::UIkkiMissileLauncherComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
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
	if (VolleysLeft > 0 && UIkkiLandingComponent::AreWeaponsOff(GetOwner()))
	{
		VolleysLeft = 0; // Posé avant la fin de la série.
	}
	if (VolleysLeft > 0)
	{
		VolleyDelayLeft -= DeltaTime;
		if (VolleyDelayLeft <= 0.f)
		{
			FireVolley();
			--VolleysLeft;
			VolleyDelayLeft = VolleyInterval;
		}
	}
}

void UIkkiMissileLauncherComponent::Fire()
{
	if (CooldownLeft > 0.f || Ammo.IsEmpty() || UIkkiLandingComponent::AreWeaponsOff(GetOwner()))
	{
		return;
	}
	FireVolley();
	// Les autres tirs suivent, à intervalle régulier (tac, tac) ; la Frénésie les multiplie.
	const int32 Volleys = Settings.Shots * FMath::Max(1, UIkkiSkillComponent::GetBuffStats(GetOwner()).MissilesPerShot);
	VolleysLeft = Volleys - 1;
	VolleyInterval = FMath::Min(MaxMissileVolleyInterval, Settings.Cooldown / (Volleys + 1));
	VolleyDelayLeft = VolleyInterval;
	CooldownLeft = Settings.Cooldown;
}

void UIkkiMissileLauncherComponent::FireVolley()
{
	// Bombardement actif : seules les munitions de l'arme sortent de la réserve, celles de la compétence sont en plus.
	UIkkiBombingComponent* Bombing = GetOwner()->FindComponentByClass<UIkkiBombingComponent>();
	if (Bombing && !Ammo.IsEmpty() && Bombing->TryFire())
	{
		for (int32 Round = 0; Round < Settings.Rounds && Ammo.TryUse(); ++Round)
		{
		}
		return;
	}
	for (int32 Round = 0; Round < Settings.Rounds && Ammo.TryUse(); ++Round)
	{
		// Côte à côte, centrés sous l'avion.
		LaunchMissile((Round - (Settings.Rounds - 1) * 0.5f) * MissileSpacing);
	}
}

FVector UIkkiMissileLauncherComponent::GetLaunchPoint(const FTransform& Pose, float SideOffset)
{
	return Pose.GetLocation() + Pose.GetUnitAxis(EAxis::X) * 350.f - Pose.GetUnitAxis(EAxis::Z) * 80.f + Pose.GetUnitAxis(EAxis::Y) * SideOffset;
}

void UIkkiMissileLauncherComponent::LaunchMissile(float SideOffset)
{
	const FTransform Pose(UIkkiTurretComponent::GetWeaponRotation(*GetOwner()), GetOwner()->GetActorLocation());
	const FVector Start = GetLaunchPoint(Pose, SideOffset);

	// Comme le canon : la cible verrouillée ne compte que si elle est dans l'angle d'acquisition et à portée au moment du tir.
	const UIkkiTargetableComponent* Target = CanGuideToLockedTarget() ? Aim->GetLockedTarget() : nullptr;
	FVector Direction = Pose.GetUnitAxis(EAxis::X);
	if (Target && Settings.TurnRate <= 0.f)
	{
		// Non guidé : droit vers l'endroit où est la cible, sans anticiper ; sans cible, droit devant (Ced).
		Direction = (Target->GetTargetLocation() - GetLaunchPoint(Pose, 0.f)).GetSafeNormal();
	}
	AActor* TargetActor = Target ? Target->GetOwner() : nullptr;
	const float Luck = FMath::FRand();
	SpawnMissile(Start, Direction, TargetActor, Luck);
	if (GetNetMode() == NM_Standalone)
	{
		return;
	}

	// Une cible non répliquée n'existerait pas chez les autres : ils voient le missile partir tout droit.
	AActor* SharedTarget = TargetActor && TargetActor->GetIsReplicated() ? TargetActor : nullptr;
	if (GetOwner()->HasAuthority())
	{
		MulticastMissile(Start, Direction, SharedTarget, Luck);
	}
	else
	{
		ServerMissile(Start, Direction, SharedTarget, Luck);
	}
}

void UIkkiMissileLauncherComponent::ServerMissile_Implementation(FVector_NetQuantize Start, FVector_NetQuantizeNormal Direction, AActor* Target, float Luck)
{
	if (IkkiNet::IsPlausibleShotOrigin(*GetOwner(), Start))
	{
		MulticastMissile(Start, Direction, Target, Luck);
	}
}

void UIkkiMissileLauncherComponent::MulticastMissile_Implementation(FVector_NetQuantize Start, FVector_NetQuantizeNormal Direction, AActor* Target, float Luck)
{
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		SpawnMissile(Start, Direction, Target, Luck); // Le pilote a déjà le sien.
	}
}

void UIkkiMissileLauncherComponent::SpawnMissile(const FVector& Start, const FVector& Direction, AActor* Target, float Luck)
{
	APawn* Shooter = Cast<APawn>(GetOwner());
	if (!Shooter)
	{
		return;
	}
	// Attaque de l'arme, de l'avion et des buffs : dégâts en plus. L'équipement et les buffs sont connus de toutes les machines.
	FIkkiMissileSettings ShotSettings = Settings;
	const FIkkiBuffStats Stats = UIkkiSkillComponent::GetBuffStats(Shooter);
	ShotSettings.Damage = Stats.GetDamage(Settings.Damage, Settings.AttackBonus + Stats.MissileAttack);
	ShotSettings.HitChance += Stats.Precision;
	if (ShotSettings.TurnRate > 0.f)
	{
		ShotSettings.BlastRadius = 0.f; // Missile guidé (Bombardier compris) : un impact normal sur sa cible ; son explosion sert aux bombardements.
	}
	UIkkiTargetableComponent* Targetable = Target ? Target->FindComponentByClass<UIkkiTargetableComponent>() : nullptr;
	AIkkiMissile::Spawn(*Shooter, Start, Direction, ShotSettings, Targetable, Luck, FIkkiShotSource());
}

bool UIkkiMissileLauncherComponent::CanGuideToLockedTarget() const
{
	return Aim.IsValid() && Aim->IsLockedTargetInAimWithin(FMath::Min(Settings.Range, Aim->Settings.MissileRange), Settings.AimHalfAngle);
}
