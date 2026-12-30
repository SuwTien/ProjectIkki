#include "Combat/IkkiBombingComponent.h"

#include "Combat/IkkiMissile.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	constexpr int32 BombingMaxRounds = 50;
}

UIkkiBombingComponent::UIkkiBombingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

const FIkkiSkillDefinition* UIkkiBombingComponent::FindActiveSkill() const
{
	const UIkkiSkillComponent* Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	return Skills ? Skills->FindActiveBombing() : nullptr;
}

bool UIkkiBombingComponent::TryFire()
{
	const FIkkiSkillDefinition* Skill = FindActiveSkill();
	if (!Skill)
	{
		return false;
	}
	const FTransform Pose(UIkkiTurretComponent::GetWeaponRotation(*GetOwner()), GetOwner()->GetActorLocation());
	const FIkkiShotSource Source{ Skill->Id, NextSalvo++ };
	SpawnSalvo(*Skill, Pose, Source);
	if (GetOwner()->HasAuthority())
	{
		MulticastSalvo(Source, Pose.GetLocation(), Pose.Rotator());
	}
	else
	{
		ServerSalvo(Source.Salvo, Pose.GetLocation(), Pose.Rotator());
	}
	return true;
}

void UIkkiBombingComponent::ServerSalvo_Implementation(uint8 Salvo, FVector_NetQuantize Location, FRotator Rotation)
{
	const FIkkiSkillDefinition* Skill = FindActiveSkill();
	if (Skill && IkkiNet::IsPlausibleShotOrigin(*GetOwner(), Location))
	{
		MulticastSalvo({ Skill->Id, Salvo }, Location, Rotation);
	}
}

void UIkkiBombingComponent::MulticastSalvo_Implementation(const FIkkiShotSource& Source, FVector_NetQuantize Location, FRotator Rotation)
{
	// Rang et maîtrises du tireur : connus de toutes les machines.
	const UIkkiSkillComponent* Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	const FIkkiSkillDefinition* Skill = Skills ? Skills->FindOwnedSkill(Source.SkillId) : nullptr;
	if (Skill && !IkkiNet::IsLocallySimulated(GetOwner()))
	{
		SpawnSalvo(*Skill, FTransform(Rotation, Location), Source); // Le pilote a déjà la sienne.
	}
}

FQuat UIkkiBombingComponent::GetGroundAxes(const FTransform& Pose) const
{
	const FVector Forward = Pose.GetUnitAxis(EAxis::X);
	FVector Heading = Forward.GetSafeNormal2D();
	if (FMath::Abs(Forward.Z) > 0.99f || Heading.IsNearlyZero())
	{
		// Nez à la verticale : le cap est donné par le haut de l'avion (devant s'il plonge, derrière s'il monte).
		Heading = (Pose.GetUnitAxis(EAxis::Z) * -FMath::Sign(Forward.Z)).GetSafeNormal2D();
	}
	return FRotator(-Settings.GroundAngle, Heading.Rotation().Yaw, 0.f).Quaternion();
}

void UIkkiBombingComponent::SpawnSalvo(const FIkkiSkillDefinition& Skill, const FTransform& Pose, const FIkkiShotSource& Source)
{
	APawn* Shooter = Cast<APawn>(GetOwner());
	const UIkkiMissileLauncherComponent* Launcher = GetOwner()->FindComponentByClass<UIkkiMissileLauncherComponent>();
	if (!Shooter || !Launcher)
	{
		return;
	}
	const bool bGround = Skill.Effect == EIkkiSkillEffect::GroundBombs;
	FIkkiMissileSettings Shot = Launcher->Settings;
	// Tout s'additionne : attaque de l'avion, de l'arme et de la compétence.
	const FIkkiBuffStats Stats = UIkkiSkillComponent::GetBuffStats(Shooter);
	Shot.Damage = Stats.GetDamage(Shot.Damage, Shot.AttackBonus + Stats.MissileAttack + Skill.GetPower());
	Shot.TurnRate = 0.f;
	// Sans cible : pas de précision, une explosion touche tous ceux du rayon (sauf évasion ou tonneau).
	Shot.HitChance = 100.f;
	if (bGround)
	{
		Shot.Speed = Settings.GroundSpeed;
		Shot.BlastRadius = Settings.GroundBlastRadius;
	}
	else if (Shot.BlastRadius <= 0.f)
	{
		Shot.BlastRadius = Settings.AirBlastRadius;
	}

	const FQuat Axes = bGround ? GetGroundAxes(Pose) : Pose.GetRotation();
	const float ConeHalfAngle = FMath::RadiansToDegrees(FMath::Atan2(Settings.SpreadAtRange, FMath::Max(1.f, Shot.Range)));
	// Avion à l'envers au sol : le côté droit de la salve part du côté gauche de l'avion, pour ne pas se croiser.
	const float PlaneSide = FVector::DotProduct(Axes.GetRightVector(), Pose.GetUnitAxis(EAxis::Y)) < 0.f ? -1.f : 1.f;
	const int32 Count = FMath::Clamp(Launcher->Settings.Rounds + Skill.Count, 1, BombingMaxRounds);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Une fois à droite, une fois à gauche ; chaque côté remplit sa moitié du cône. Sans hasard : toutes les machines voient la même salve.
		const float Side = Index % 2 == 0 ? 1.f : -1.f;
		const int32 SideCount = (Count + (Index % 2 == 0 ? 1 : 0)) / 2;
		const int32 SideIndex = Index / 2;
		const float Around = FMath::DegreesToRadians(-90.f + 180.f * (SideIndex + 0.5f) / SideCount);
		const float Opening = ConeHalfAngle * (SideIndex % 2 == 0 ? 1.f : 0.5f);
		const FRotator Spread(Opening * FMath::Sin(Around), Side * Opening * FMath::Cos(Around), 0.f);
		const FVector Direction = Axes.RotateVector(Spread.Vector());
		AIkkiMissile::Spawn(*Shooter, UIkkiMissileLauncherComponent::GetLaunchPoint(Pose, Side * PlaneSide * Settings.LaunchPointOffset), Direction, Shot, nullptr, 0.f, Source); // Il explose : un tirage par cible, pas de chance commune.
	}
}
