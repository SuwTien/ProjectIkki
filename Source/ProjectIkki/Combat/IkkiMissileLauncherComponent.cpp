#include "Combat/IkkiMissileLauncherComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiMissile.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Écart entre deux missiles d'un même tir, en cm. */
	constexpr float MissileSideSpacing = 250.f;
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
}

void UIkkiMissileLauncherComponent::Fire()
{
	if (CooldownLeft > 0.f)
	{
		return;
	}

	const AActor* OwningActor = GetOwner();
	const FVector Forward = OwningActor->GetActorForwardVector();
	const FVector Right = OwningActor->GetActorRightVector();
	const FVector Center = OwningActor->GetActorLocation() + Forward * 350.f - OwningActor->GetActorUpVector() * 80.f;

	// Buffs : dégâts en plus, et plusieurs missiles par tir (Frénésie), côte à côte sous les ailes.
	const FIkkiBuffStats Buffs = UIkkiSkillComponent::GetBuffStats(OwningActor);
	FIkkiMissileSettings ShotSettings = Settings;
	ShotSettings.Damage *= Buffs.DamageFactor;

	// Comme le canon : guidé seulement si la cible verrouillée est dans le cercle et à portée des missiles au moment du tir.
	UIkkiTargetableComponent* Target = CanGuideToLockedTarget() ? Aim->GetLockedTarget() : nullptr;

	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.Instigator = Cast<APawn>(GetOwner());
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const int32 Count = FMath::Max(1, Buffs.MissilesPerShot);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Side = (Index - (Count - 1) * 0.5f) * MissileSideSpacing;
		if (AIkkiMissile* Missile = GetWorld()->SpawnActor<AIkkiMissile>(Center + Right * Side, Forward.Rotation(), Params))
		{
			Missile->Launch(ShotSettings, Target, Forward);
		}
	}
	CooldownLeft = Settings.Cooldown;
}

bool UIkkiMissileLauncherComponent::CanGuideToLockedTarget() const
{
	return Aim.IsValid() && Aim->IsLockedTargetInAimWithin(Settings.Range);
}
