#include "Combat/IkkiMissile.h"

#include "Combat/IkkiBlast.h"
#include "Combat/IkkiHitRoll.h"
#include "Combat/IkkiMissileHitComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace
{
	constexpr int32 MaxTrailPoints = 12;
	constexpr float TrailInterval = 0.04f;
	/** Taille d'un missile explosif par rapport à un missile normal. */
	constexpr float ExplosiveMissileScale = 2.f;
}

AIkkiMissile::AIkkiMissile()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Body"), FVector::ZeroVector, FVector(1.6f, 0.25f, 0.25f), false);
}

void AIkkiMissile::Spawn(APawn& Shooter, const FVector& Start, const FVector& Direction, const FIkkiMissileSettings& Settings, UIkkiTargetableComponent* Target, float Luck, const FIkkiShotSource& Source)
{
	FActorSpawnParameters Params;
	Params.Owner = &Shooter;
	Params.Instigator = &Shooter;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AIkkiMissile* Missile = Shooter.GetWorld()->SpawnActor<AIkkiMissile>(Start, Direction.Rotation(), Params))
	{
		Missile->Luck = Luck;
		Missile->Source = Source;
		Missile->Launch(Settings, Target, Direction);
	}
}

void AIkkiMissile::Launch(const FIkkiMissileSettings& InSettings, UIkkiTargetableComponent* InTarget, const FVector& Direction)
{
	Settings = InSettings;
	if (Settings.BlastRadius > 0.f)
	{
		Settings.Lifetime = Settings.Range / FMath::Max(1.f, Settings.Speed); // Missile explosif : il s'arrête au bout de sa portée.
		SetActorScale3D(FVector(ExplosiveMissileScale));
	}
	Target = InTarget;
	Velocity = Direction.GetSafeNormal() * Settings.Speed;
	SetActorRotation(Velocity.Rotation());
	UIkkiVisualLibrary::ApplyColor(Body, FLinearColor(1.f, 1.f, 0.9f));
	AddTrailPoint();
}

void AIkkiMissile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Age += DeltaTime;
	if (Age >= Settings.Lifetime)
	{
		if (Settings.BlastRadius > 0.f)
		{
			Explode(GetActorLocation());
		}
		Destroy();
		return;
	}

	SteerTowardTarget(DeltaTime);

	// Contre le décor ou le sol, le missile disparaît. Les avions (canal Pawn) ne l'arrêtent pas.
	const FVector Start = GetActorLocation();
	const FVector End = Start + Velocity * DeltaTime;
	FHitResult Hit;
	FCollisionQueryParams Params(TEXT("IkkiMissile"), false, this);
	if (GetInstigator())
	{
		Params.AddIgnoredActor(GetInstigator());
	}
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		if (Settings.BlastRadius > 0.f)
		{
			Explode(Hit.ImpactPoint);
		}
		Destroy();
		return;
	}

	SetActorLocationAndRotation(End, Velocity.Rotation());

	TrailTimer += DeltaTime;
	if (TrailTimer >= TrailInterval)
	{
		TrailTimer = 0.f;
		AddTrailPoint();
	}

	if (Settings.BlastRadius > 0.f)
	{
		FVector Center;
		if (CheckProximity(Start, Center))
		{
			Explode(Center);
			Destroy();
		}
	}
	else if (CheckTargetHit(Start))
	{
		Destroy();
	}
}

void AIkkiMissile::Explode(const FVector& Center)
{
	IkkiBlast::Explode(*GetWorld(), Center, { Settings.BlastRadius, Settings.Damage, Settings.HitChance, GetInstigator(), Source });
}

bool AIkkiMissile::CheckProximity(const FVector& PreviousLocation, FVector& OutCenter)
{
	const FVector Location = GetActorLocation();
	float FirstPassed = TNumericLimits<float>::Max();
	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(GetWorld(), Targets);
	for (const UIkkiTargetableComponent* Enemy : Targets)
	{
		if (!IkkiBlast::IsEnemy(GetInstigator(), *Enemy) || Dodged.Contains(Enemy))
		{
			continue;
		}
		const FVector Closest = FMath::ClosestPointOnSegment(Enemy->GetTargetLocation(), PreviousLocation, Location);
		const float Distance = FVector::Dist(Enemy->GetTargetLocation(), Closest);
		// Tonneau à temps : cette cible l'a esquivé pour de bon, les suivantes non.
		if (Distance <= FMath::Max(Settings.DodgeDistance, Settings.BlastRadius) && IkkiBlast::DodgesMissile(*Enemy))
		{
			Dodged.Add(Enemy);
			continue;
		}

		// Il n'explose pas au bord du rayon mais au plus près : dès que la distance ne diminue plus.
		const float* LastDistance = Approaching.Find(Enemy);
		const bool bInRadius = Distance <= Settings.BlastRadius;
		if ((bInRadius && !Closest.Equals(Location)) || (LastDistance && Distance >= *LastDistance))
		{
			const float Passed = FVector::Dist(PreviousLocation, Closest);
			if (Passed < FirstPassed)
			{
				FirstPassed = Passed;
				OutCenter = Closest;
			}
		}
		else if (bInRadius)
		{
			Approaching.Add(Enemy, Distance);
		}
	}
	return FirstPassed < TNumericLimits<float>::Max();
}

void AIkkiMissile::SteerTowardTarget(float DeltaTime)
{
	const UIkkiTargetableComponent* TargetComponent = Target.Get();
	if (!TargetComponent || !TargetComponent->IsAvailable())
	{
		return;
	}

	const FVector ToTarget = TargetComponent->GetTargetLocation() - GetActorLocation();
	if (ToTarget.SizeSquared() > FMath::Square(Settings.Range))
	{
		return; // Hors de la portée de poursuite : tout droit.
	}

	// Tourne la direction vers la cible, au plus TurnRate degrés par seconde.
	const FVector Current = Velocity.GetSafeNormal();
	const FVector Desired = ToTarget.GetSafeNormal();
	const float MaxStep = FMath::DegreesToRadians(Settings.TurnRate * DeltaTime);
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Current, Desired), -1.f, 1.f));
	const FVector NewDirection = Angle <= MaxStep
		? Desired
		: FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Current, Desired), MaxStep / Angle).RotateVector(Current);
	Velocity = NewDirection.GetSafeNormal() * Settings.Speed;
}

bool AIkkiMissile::CheckTargetHit(const FVector& PreviousLocation)
{
	UIkkiTargetableComponent* TargetComponent = Target.Get();
	if (!TargetComponent || !TargetComponent->IsAvailable())
	{
		return false;
	}
	// Au plus près sur le trajet de cette image : un missile rapide ne saute pas par-dessus sa cible.
	const float Distance = FMath::PointDistToSegment(TargetComponent->GetTargetLocation(), PreviousLocation, GetActorLocation());

	// Tonneau à temps : le missile est perdu, il file tout droit et ne touchera plus personne.
	if (Distance <= Settings.DodgeDistance && IkkiBlast::DodgesMissile(*TargetComponent))
	{
		Target.Reset();
		return false;
	}

	if (Distance > Settings.HitRadius)
	{
		return false;
	}
	// Arrivé sur la cible : un seul tirage (précision moins évasion). Raté, il passe à côté et file tout droit.
	if (!IkkiHitRoll::RollWithLuck(Settings.HitChance, *TargetComponent->GetOwner(), GetInstigator(), Luck))
	{
		Target.Reset();
		return false;
	}
	UIkkiMissileHitComponent::ApplyHit(*TargetComponent->GetOwner(), Settings.Damage, GetInstigator(), Source);
	return true;
}

void AIkkiMissile::AddTrailPoint()
{
	Trail.Add(GetActorLocation());
	if (Trail.Num() > MaxTrailPoints)
	{
		Trail.RemoveAt(0);
	}
}
