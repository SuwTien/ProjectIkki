#include "Combat/IkkiMissileLauncherComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiMissile.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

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
	const FVector Start = OwningActor->GetActorLocation() + Forward * 350.f - OwningActor->GetActorUpVector() * 80.f;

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
	const bool bGuided = Aim.IsValid() && Aim->IsLockedTargetInAim()
		&& FVector::DistSquared(GetOwner()->GetActorLocation(), Aim->GetLockedTarget()->GetTargetLocation()) <= FMath::Square(Settings.Range);
	Missile->Launch(Settings, bGuided ? Aim->GetLockedTarget() : nullptr, Forward);
	CooldownLeft = Settings.Cooldown;
}
