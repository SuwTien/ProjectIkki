#include "Combat/IkkiCannonComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "GameFramework/Actor.h"

UIkkiCannonComponent::UIkkiCannonComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiCannonComponent::BeginPlay()
{
	Super::BeginPlay();
	Aim = GetOwner()->FindComponentByClass<UIkkiAimComponent>();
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

	Cooldown = FMath::Max(0.f, Cooldown - DeltaTime);
	if (bTriggerHeld && Cooldown <= 0.f)
	{
		FireOnce();
		Cooldown = Settings.FireInterval;
	}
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
	const FVector Muzzle = GetOwner()->GetActorLocation() + GetOwner()->GetActorForwardVector() * 300.f;

	// Touche assurée si la cible ciblée est dans le cercle et à portée ; sinon la balle se perd vers le centre de l'écran.
	UIkkiTargetableComponent* Target = AimComponent->GetLockedTarget();
	const bool bHit = Target && AimComponent->IsLockedTargetInAim();
	const FVector End = bHit ? Target->GetTargetLocation() : ViewLocation + ViewDirection * AimComponent->Settings.Range;
	Tracers.Add({ Muzzle, End, Settings.TracerLifetime });

	if (bHit)
	{
		if (UIkkiHealthComponent* Health = Target->GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
		{
			Health->ApplyDamage(Settings.Damage);
		}
	}
}
