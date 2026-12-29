#include "Combat/IkkiBombingComponent.h"

#include "Combat/IkkiMissile.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Data/IkkiSkillDefinition.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

UIkkiBombingComponent::UIkkiBombingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UIkkiBombingComponent::Launch(const FIkkiSkillDefinition& Skill)
{
	const UIkkiMissileLauncherComponent* Launcher = GetOwner()->FindComponentByClass<UIkkiMissileLauncherComponent>();
	if (!Skill.IsBombing() || !Launcher || !GetOwner()->HasAuthority())
	{
		return;
	}
	const bool bGround = Skill.Effect == EIkkiSkillEffect::GroundBombs;
	FVector Side = GetOwner()->GetActorRightVector();
	const FVector Direction = bGround ? GetGroundDirection(Side) : GetOwner()->GetActorForwardVector();
	// Tout s'additionne : attaque de l'avion, de l'arme et de la compétence.
	const FIkkiMissileSettings& Weapon = Launcher->Settings;
	const float Damage = UIkkiSkillComponent::GetBuffStats(GetOwner()).GetDamage(Weapon.Damage, Weapon.AttackBonus + Skill.Power);
	MulticastSalvo(bGround, static_cast<uint8>(FMath::Clamp(Weapon.Rounds + Skill.Count, 1, 50)), Damage, GetOwner()->GetActorLocation(), Direction, Side);
}

FVector UIkkiBombingComponent::GetGroundDirection(FVector& OutSide) const
{
	const FVector Forward = GetOwner()->GetActorForwardVector();
	FVector Heading = Forward.GetSafeNormal2D();
	if (FMath::Abs(Forward.Z) > 0.99f || Heading.IsNearlyZero())
	{
		// Nez à la verticale : le cap est donné par le haut de l'avion (devant s'il plonge, derrière s'il monte).
		Heading = (GetOwner()->GetActorUpVector() * -FMath::Sign(Forward.Z)).GetSafeNormal2D();
	}
	OutSide = FVector::CrossProduct(FVector::UpVector, Heading);
	const float Angle = FMath::DegreesToRadians(Settings.GroundAngle);
	return Heading * FMath::Cos(Angle) - FVector::UpVector * FMath::Sin(Angle);
}

void UIkkiBombingComponent::MulticastSalvo_Implementation(bool bGround, uint8 Count, float Damage, FVector_NetQuantize Start, FVector_NetQuantizeNormal Direction, FVector_NetQuantizeNormal Side)
{
	APawn* Shooter = Cast<APawn>(GetOwner());
	const UIkkiMissileLauncherComponent* Launcher = GetOwner()->FindComponentByClass<UIkkiMissileLauncherComponent>();
	if (!Shooter || !Launcher)
	{
		return;
	}
	FIkkiMissileSettings Shot = Launcher->Settings;
	Shot.Damage = Damage;
	Shot.TurnRate = 0.f;
	if (bGround)
	{
		Shot.Speed = Settings.GroundSpeed;
		Shot.BlastRadius = Settings.GroundBlastRadius;
		Shot.Lifetime = Settings.GroundLifetime;
	}
	else if (Shot.BlastRadius <= 0.f)
	{
		Shot.BlastRadius = Settings.AirBlastRadius;
	}
	const float Spacing = bGround ? Settings.GroundSpacing : Settings.AirSpacing;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Offset = FVector(Side) * ((Index - (Count - 1) * 0.5f) * Spacing);
		AIkkiMissile::Spawn(*Shooter, FVector(Start) + Offset, Direction, Shot, nullptr);
	}
}
