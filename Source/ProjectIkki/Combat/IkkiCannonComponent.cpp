#include "Combat/IkkiCannonComponent.h"
#include "Skills/IkkiSkillComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiHitRoll.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Flight/IkkiLandingComponent.h"
#include "GameFramework/Actor.h"
#include "Mastery/IkkiMasteryXpComponent.h"

namespace
{
	/** Marge de portée acceptée par le serveur (les positions qu'il voit ont un peu de retard). */
	constexpr float HitRangeTolerance = 1.5f;
}

UIkkiCannonComponent::UIkkiCannonComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiCannonComponent::BeginPlay()
{
	Super::BeginPlay();
	Aim = GetOwner()->FindComponentByClass<UIkkiAimComponent>();
	Turret = GetOwner()->FindComponentByClass<UIkkiTurretComponent>();
}

void UIkkiCannonComponent::SetTriggerHeld(bool bHeld)
{
	bTriggerHeld = bHeld;
}

void UIkkiCannonComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (int32 Index = Tracers.Num() - 1; Index >= 0; --Index)
	{
		Tracers[Index].TimeLeft -= DeltaTime;
		if (Tracers[Index].TimeLeft <= 0.f)
		{
			Tracers.RemoveAtSwap(Index);
		}
	}

	Cooldown -= DeltaTime;
	if (bTriggerHeld && Cooldown <= 0.f && !Ammo.IsEmpty() && !UIkkiLandingComponent::AreWeaponsOff(GetOwner()))
	{
		const int32 Rounds = Settings.Shots * Settings.Rounds;
		for (int32 Round = 0; Round < Rounds && Ammo.TryUse(); ++Round)
		{
			FireOnce();
		}
		// Le retard d'une image compte pour la balle suivante : la cadence est exacte à toute vitesse d'affichage.
		Cooldown = FMath::Max(0.f, Cooldown + Settings.FireInterval * UIkkiSkillComponent::GetBuffStats(GetOwner()).CannonIntervalFactor);
	}
	Cooldown = FMath::Max(0.f, Cooldown);
}

void UIkkiCannonComponent::FireOnce()
{
	const UIkkiAimComponent* AimComponent = Aim.Get();
	if (!AimComponent)
	{
		return;
	}

	FVector ViewLocation, ViewDirection;
	AimComponent->GetView(ViewLocation, ViewDirection);
	if (IsTurretOn())
	{
		// Tourelle : la balle part dans l'axe du canon, même s'il n'a pas fini de tourner vers le viseur.
		ViewLocation = GetMuzzle();
		ViewDirection = Turret->GetCannonRotation().Vector();
	}

	// Cible ciblée dans le cercle : tirage au sort (précision, réduite au-delà de la portée du canon, moins évasion). Sinon la balle se perd vers le centre de l'écran.
	// Ce que le tireur voit sur son écran fait foi (le serveur vérifie seulement que c'est possible).
	UIkkiTargetableComponent* Target = AimComponent->GetLockedTarget();
	AActor* HitActor = (Target && CanHitLockedTarget() && IkkiHitRoll::Roll(GetHitChanceAtLockedTarget(), *Target->GetOwner(), GetOwner())) ? Target->GetOwner() : nullptr;
	const FVector MissEnd = ViewLocation + ViewDirection * FMath::Max(Settings.Range, GetLockedTargetDistance()); // Une balle perdue va aussi loin que la cible.
	AddTracerTo(HitActor, MissEnd);

	// Le tireur est aussi le serveur : dégâts tout de suite.
	if (HitActor && HitActor->HasAuthority())
	{
		ApplyHit(*HitActor);
	}

	if (GetNetMode() == NM_Standalone)
	{
		return;
	}

	// Un acteur non répliqué n'existe pas chez les autres : on envoie une balle perdue à sa place.
	AActor* SharedHit = (HitActor && HitActor->GetIsReplicated()) ? HitActor : nullptr;
	const FVector SharedEnd = HitActor && !SharedHit ? HitActor->GetActorLocation() : MissEnd;
	if (GetOwner()->HasAuthority())
	{
		MulticastShot(SharedHit, SharedEnd);
	}
	else
	{
		ServerFire(SharedHit, SharedEnd);
	}
}

bool UIkkiCannonComponent::IsTurretOn() const
{
	return Turret.IsValid() && Turret->IsDeployed();
}

void UIkkiCannonComponent::ApplyHit(AActor& HitActor)
{
	if (UIkkiHealthComponent* Health = HitActor.FindComponentByClass<UIkkiHealthComponent>())
	{
		UIkkiMasteryXpComponent::ReportCannonHit(GetOwner(), HitActor);
		Health->ApplyDamage(GetShotDamage(), GetOwner());
	}
}

float UIkkiCannonComponent::GetShotDamage() const
{
	// Tout s'additionne : attaque de l'avion et des buffs, de l'arme, et du mode tourelle.
	const UIkkiSkillComponent* Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	const FIkkiSkillDefinition* TurretSkill = Skills ? Skills->FindActiveTurret() : nullptr;
	return UIkkiSkillComponent::GetBuffStats(GetOwner()).GetDamage(Settings.Damage, Settings.AttackBonus + (TurretSkill ? TurretSkill->GetPower() : 0.f));
}

FVector UIkkiCannonComponent::GetMuzzle() const
{
	if (IsTurretOn())
	{
		return Turret->GetMuzzle();
	}
	return GetOwner()->GetActorLocation() + GetOwner()->GetActorForwardVector() * 300.f;
}

void UIkkiCannonComponent::AddTracerTo(AActor* HitActor, const FVector& MissEnd)
{
	const UIkkiTargetableComponent* Target = HitActor ? HitActor->FindComponentByClass<UIkkiTargetableComponent>() : nullptr;
	const FVector End = Target ? Target->GetTargetLocation() : MissEnd;
	Tracers.Add({ GetMuzzle(), End, Settings.TracerLifetime });
}

bool UIkkiCannonComponent::IsPlausibleHit(const AActor* HitActor) const
{
	const UIkkiAimComponent* AimComponent = Aim.Get();
	if (!HitActor || HitActor == GetOwner() || !AimComponent)
	{
		return false;
	}
	const float MaxRange = AimComponent->Settings.CannonRange * HitRangeTolerance;
	return FVector::DistSquared(GetOwner()->GetActorLocation(), HitActor->GetActorLocation()) <= FMath::Square(MaxRange);
}

void UIkkiCannonComponent::ServerFire_Implementation(AActor* HitActor, FVector_NetQuantize MissEnd)
{
	if (HitActor && IsPlausibleHit(HitActor))
	{
		ApplyHit(*HitActor);
	}
	MulticastShot(HitActor, MissEnd);
}

void UIkkiCannonComponent::MulticastShot_Implementation(AActor* HitActor, FVector_NetQuantize MissEnd)
{
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		AddTracerTo(HitActor, MissEnd); // Le tireur a déjà sa balle.
	}
}

bool UIkkiCannonComponent::CanHitLockedTarget() const
{
	if (IsTurretOn() && !Turret->IsCannonOnView())
	{
		return false; // Le canon tourne encore.
	}
	if (!Aim.IsValid() || !Aim->IsLockedTargetInAimWithin(Aim->Settings.CannonRange, Settings.AimHalfAngle))
	{
		return false;
	}
	// Trop loin pour sa précision, ou mob d'un niveau intouchable : 0.
	const UIkkiTargetableComponent* Target = Aim->GetLockedTarget();
	return Target && IkkiHitRoll::GetChance(GetHitChanceAtLockedTarget(), *Target->GetOwner(), GetOwner()) > 0.f;
}

bool UIkkiCannonComponent::IsLockedTargetInCannonRange() const
{
	return CanHitLockedTarget() && GetLockedTargetDistance() <= Settings.Range;
}

float UIkkiCannonComponent::GetLockedTargetDistance() const
{
	const UIkkiTargetableComponent* Target = Aim.IsValid() ? Aim->GetLockedTarget() : nullptr;
	return Target ? FVector::Dist(GetOwner()->GetActorLocation(), Target->GetTargetLocation()) : 0.f;
}

float UIkkiCannonComponent::GetHitChanceAtLockedTarget() const
{
	return IkkiHitRoll::GetChanceAtDistance(Settings.HitChance + UIkkiSkillComponent::GetBuffStats(GetOwner()).Precision, GetLockedTargetDistance(), Settings.Range, Settings.RangeLoss);
}
