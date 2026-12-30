#include "Mobs/IkkiMobAttackComponent.h"

#include "Combat/IkkiCombatStateComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMobShot.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Flight/IkkiAircraftPawn.h"
#include "Mobs/IkkiMob.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Le serveur revoit sa cible quelques fois par seconde (pas à chaque image : 200 mobs). */
	constexpr float MobAttackThinkInterval = 0.25f;
	/** Une cible qui s'éloigne au-delà de portée x ce facteur est oubliée. */
	constexpr float MobAttackLeashFactor = 1.5f;
	/** Touché ou provoqué, il tire au plus tard après ce temps, en s. */
	constexpr float MobRiposteDelay = 0.5f;
	/** Départ du tir devant le mob, en cm. */
	constexpr float MobShotMuzzleOffset = 400.f;
	/** Marge sur la durée de vie d'un tir pour accepter une touche annoncée (réseau), en s. */
	constexpr float MobShotLateTolerance = 1.f;
	/** Vitesse de cible estimée au plus (une réapparition ne doit pas fausser la visée), en cm/s. */
	constexpr float MobAttackMaxLeadSpeed = 20000.f;
}

UIkkiMobAttackComponent::UIkkiMobAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiMobAttackComponent::Setup(const FIkkiMobSettings& InSettings)
{
	Temper = InSettings.Temper;
	Attack = InSettings.Attack;
}

void UIkkiMobAttackComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiMobAttackComponent, Target);
	DOREPLIFETIME_CONDITION(UIkkiMobAttackComponent, Attack, COND_InitialOnly);
}

bool UIkkiMobAttackComponent::CanAttack(const APawn* Pawn) const
{
	if (!IsValid(Pawn) || Pawn->IsHidden() || Attack.Type == EIkkiMobAttackType::None || GetOwner()->IsHidden())
	{
		return false;
	}
	const UIkkiHealthComponent* Health = Pawn->FindComponentByClass<UIkkiHealthComponent>();
	return Health && !Health->IsDead();
}

void UIkkiMobAttackComponent::NotifyDamaged(AActor* DamageInstigator)
{
	APawn* Attacker = Cast<APawn>(DamageInstigator);
	if (Temper != EIkkiMobTemper::Peaceful && !Target && CanAttack(Attacker))
	{
		Target = Attacker;
		FireCooldown = FMath::Min(FireCooldown, MobRiposteDelay);
		GetOwner()->ForceNetUpdate();
	}
}

void UIkkiMobAttackComponent::Taunt(APawn& Taunter, float Duration)
{
	if (Temper == EIkkiMobTemper::Peaceful || Temper == EIkkiMobTemper::Flee || !CanAttack(&Taunter))
	{
		return;
	}
	Target = &Taunter;
	TauntEndTime = GetWorld()->GetTimeSeconds() + Duration;
	TargetVelocity = FVector::ZeroVector;
	LastTargetLocation = Taunter.GetActorLocation();
	ThinkTime = MobAttackThinkInterval;
	FireCooldown = FMath::Min(FireCooldown, MobRiposteDelay);
	GetOwner()->ForceNetUpdate();
}

void UIkkiMobAttackComponent::ClearTarget()
{
	TauntEndTime = 0.0;
	Target = nullptr;
	GetOwner()->ForceNetUpdate();
}

APawn* UIkkiMobAttackComponent::FindNearestPlayer() const
{
	APawn* Best = nullptr;
	float BestDistSq = FMath::Square(Attack.Range);
	const FVector Here = GetOwner()->GetActorLocation();
	for (TActorIterator<AIkkiAircraftPawn> It(GetWorld()); It; ++It)
	{
		const float DistSq = FVector::DistSquared(Here, It->GetActorLocation());
		if (DistSq < BestDistSq && CanAttack(*It))
		{
			Best = *It;
			BestDistSq = DistSq;
		}
	}
	return Best;
}

void UIkkiMobAttackComponent::UpdateTarget()
{
	APawn* Previous = Target;
	const bool bTaunted = GetWorld()->GetTimeSeconds() < TauntEndTime;
	if (Target && (!CanAttack(Target) || (!bTaunted && FVector::Dist(GetOwner()->GetActorLocation(), Target->GetActorLocation()) > Attack.Range * MobAttackLeashFactor)))
	{
		Target = nullptr;
	}
	if (!Target && Temper == EIkkiMobTemper::Aggressive)
	{
		Target = FindNearestPlayer();
	}
	if (Target != Previous)
	{
		GetOwner()->ForceNetUpdate();
		TargetVelocity = FVector::ZeroVector;
	}
	else if (Target)
	{
		// Vitesse de la cible estimée d'après ses positions (le serveur ne simule pas le vol des joueurs).
		TargetVelocity = ((Target->GetActorLocation() - LastTargetLocation) / MobAttackThinkInterval).GetClampedToMaxSize(MobAttackMaxLeadSpeed);
	}
	UIkkiCombatStateComponent::Notify(Target);
	LastTargetLocation = Target ? Target->GetActorLocation() : FVector::ZeroVector;
}

void UIkkiMobAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Chaque machine : la flèche rouge chez le joueur visé.
	if (UIkkiTargetableComponent* Targetable = GetOwner()->FindComponentByClass<UIkkiTargetableComponent>())
	{
		Targetable->SetTargetingPlayer(Target && Target->IsLocallyControlled());
	}

	if (!GetOwner()->HasAuthority() || Temper == EIkkiMobTemper::Peaceful || IsCharging())
	{
		return;
	}
	FireCooldown -= DeltaTime;
	ThinkTime -= DeltaTime;
	if (ThinkTime <= 0.f)
	{
		ThinkTime = MobAttackThinkInterval;
		UpdateTarget();
	}
	if (Target && FireCooldown <= 0.f && FVector::Dist(GetOwner()->GetActorLocation(), Target->GetActorLocation()) <= Attack.Range)
	{
		Fire(*Target);
		FireCooldown = Attack.FireInterval;
	}
}

bool UIkkiMobAttackComponent::IsCharging() const
{
	const AIkkiMob* Mob = Cast<AIkkiMob>(GetOwner());
	return Mob && Mob->IsCharging();
}

void UIkkiMobAttackComponent::Fire(APawn& Victim)
{
	// Visée arcade : là où sera l'avion s'il garde son cap (une fois), pour qu'on doive virer pour esquiver.
	// Missile et kamikaze partent pareil, puis virent vers l'avion (AIkkiMobShot).
	const FVector Here = GetOwner()->GetActorLocation();
	const FVector VictimLocation = Victim.GetActorLocation();
	const float TravelTime = FVector::Dist(Here, VictimLocation) / FMath::Max(1.f, Attack.ShotSpeed);
	const FVector Aim = VictimLocation + TargetVelocity * TravelTime;
	const FVector Direction = (Aim - Here).GetSafeNormal();
	const bool bCharge = Attack.Type == EIkkiMobAttackType::Kamikaze; // C'est le mob lui-même qui part, d'où il est.
	const FVector Start = bCharge ? Here : Here + Direction * MobShotMuzzleOffset * GetOwner()->GetActorScale3D().X;

	const int32 ShotId = NextShotId++;
	const float Now = GetWorld()->GetTimeSeconds();
	PendingShots.Add(ShotId, { &Victim, Now });
	// Ménage : les vieux tirs ne toucheront plus.
	for (auto It = PendingShots.CreateIterator(); It; ++It)
	{
		if (Now - It.Value().FireTime > Attack.GetShotLifetime() + MobShotLateTolerance)
		{
			It.RemoveCurrent();
		}
	}
	if (bCharge)
	{
		MulticastCharge(Start, Direction * Attack.ShotSpeed, ShotId, &Victim);
	}
	else
	{
		MulticastFire(Start, Direction * Attack.ShotSpeed, ShotId, &Victim);
	}
	GetOwner()->ForceNetUpdate();
}

void UIkkiMobAttackComponent::MulticastFire_Implementation(FVector_NetQuantize Start, FVector_NetQuantize Velocity, int32 ShotId, APawn* Victim)
{
	AIkkiMobShot::Launch(GetWorld(), Start, Velocity, Attack, this, ShotId, Victim);
}

void UIkkiMobAttackComponent::MulticastCharge_Implementation(FVector_NetQuantize Start, FVector_NetQuantize Velocity, int32 ShotId, APawn* Victim)
{
	AIkkiMobShot::Launch(GetWorld(), Start, Velocity, Attack, this, ShotId, Victim);
}

void UIkkiMobAttackComponent::ConfirmHit(int32 ShotId, APawn* Victim)
{
	const FPendingShot* Shot = PendingShots.Find(ShotId);
	if (!Shot || Shot->Victim.Get() != Victim || !Victim)
	{
		return;
	}
	PendingShots.Remove(ShotId); // Un tir ne touche qu'une fois.
	AIkkiMob* Kamikaze = Attack.Type == EIkkiMobAttackType::Kamikaze ? Cast<AIkkiMob>(GetOwner()) : nullptr;
	if (Kamikaze)
	{
		const UIkkiHealthComponent* MobHealth = Kamikaze->FindComponentByClass<UIkkiHealthComponent>();
		if (MobHealth && MobHealth->IsDead())
		{
			return; // Abattu juste avant d'arriver.
		}
		Kamikaze->Sacrifice();
	}
	if (UIkkiHealthComponent* Health = Victim->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->ApplyDamage(Attack.Damage, GetOwner());
	}
}
