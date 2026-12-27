#include "Combat/IkkiMissile.h"

#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiHitRoll.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"

namespace
{
	constexpr int32 MaxTrailPoints = 12;
	constexpr float TrailInterval = 0.04f;
}

AIkkiMissile::AIkkiMissile()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Body"), FVector::ZeroVector, FVector(1.6f, 0.25f, 0.25f), false);
}

void AIkkiMissile::Launch(const FIkkiMissileSettings& InSettings, UIkkiTargetableComponent* InTarget, const FVector& Direction)
{
	Settings = InSettings;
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

	if (CheckTargetHit(Start))
	{
		Destroy();
	}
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
	const UIkkiRollComponent* Roll = TargetComponent->GetOwner()->FindComponentByClass<UIkkiRollComponent>();
	if (Roll && Roll->IsRolling() && Distance <= Settings.DodgeDistance)
	{
		Target.Reset();
		return false;
	}

	if (Distance > Settings.HitRadius)
	{
		return false;
	}
	// Arrivé sur la cible : un seul tirage (précision moins évasion). Raté, il passe à côté et file tout droit.
	if (!IkkiHitRoll::Roll(Settings.HitChance, *TargetComponent->GetOwner()))
	{
		Target.Reset();
		return false;
	}
	if (UIkkiHealthComponent* Health = TargetComponent->GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->ApplyDamage(Settings.Damage, GetInstigator());
	}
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
