#include "Combat/IkkiAimComponent.h"

#include "Combat/IkkiTargetableComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UIkkiAimComponent::UIkkiAimComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiAimComponent::GetView(FVector& OutLocation, FVector& OutDirection) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const AController* Controller = OwnerPawn ? OwnerPawn->GetController() : nullptr;
	if (!Controller)
	{
		OutLocation = GetOwner()->GetActorLocation();
		OutDirection = GetOwner()->GetActorForwardVector();
		return;
	}

	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(OutLocation, ViewRotation);
	OutDirection = ViewRotation.Vector();
}

bool UIkkiAimComponent::IsInAim(const UIkkiTargetableComponent& Target, const FVector& ViewLocation, const FVector& ViewDirection) const
{
	if (!IsInLockRange(Target))
	{
		return false;
	}
	const FVector TargetLocation = Target.GetTargetLocation();
	const float MinCos = FMath::Cos(FMath::DegreesToRadians(Settings.AimHalfAngle));
	return FVector::DotProduct((TargetLocation - ViewLocation).GetSafeNormal(), ViewDirection) >= MinCos;
}

UIkkiTargetableComponent* UIkkiAimComponent::FindAimedTarget() const
{
	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(GetWorld(), Targets);

	FVector ViewLocation, ViewDirection;
	GetView(ViewLocation, ViewDirection);
	const FVector OwnLocation = GetOwner()->GetActorLocation();

	UIkkiTargetableComponent* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (UIkkiTargetableComponent* Target : Targets)
	{
		if (Target->GetOwner() == GetOwner() || !IsInAim(*Target, ViewLocation, ViewDirection))
		{
			continue;
		}
		const float Distance = FVector::Dist(OwnLocation, Target->GetTargetLocation());
		if (Distance < BestDistance)
		{
			Best = Target;
			BestDistance = Distance;
		}
	}
	return Best;
}

void UIkkiAimComponent::ToggleLock()
{
	// Une cible dans le cercle : on la cible (ou on change de cible). Cercle vide : on annule.
	LockedTarget = FindAimedTarget();
}

bool UIkkiAimComponent::IsLockedTargetInAim() const
{
	const UIkkiTargetableComponent* Target = LockedTarget.Get();
	if (!Target)
	{
		return false;
	}
	FVector ViewLocation, ViewDirection;
	GetView(ViewLocation, ViewDirection);
	return IsInAim(*Target, ViewLocation, ViewDirection);
}

void UIkkiAimComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// La cible ciblée est perdue si elle disparaît ou sort de portée.
	const UIkkiTargetableComponent* Target = LockedTarget.Get();
	if (Target && (!Target->IsAvailable() || !IsInLockRange(*Target)))
	{
		LockedTarget.Reset();
	}
}

bool UIkkiAimComponent::IsInLockRange(const UIkkiTargetableComponent& Target) const
{
	return FVector::DistSquared(GetOwner()->GetActorLocation(), Target.GetTargetLocation()) <= FMath::Square(Settings.Range);
}

bool UIkkiAimComponent::IsLockedTargetInAimWithin(float Range) const
{
	const UIkkiTargetableComponent* Target = LockedTarget.Get();
	return Target && IsLockedTargetInAim()
		&& FVector::DistSquared(GetOwner()->GetActorLocation(), Target->GetTargetLocation()) <= FMath::Square(Range);
}
