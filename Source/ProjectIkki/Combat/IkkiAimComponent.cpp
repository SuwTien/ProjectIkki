#include "Combat/IkkiAimComponent.h"

#include "Combat/IkkiTargetableComponent.h"

UIkkiTargetableComponent* UIkkiAimComponent::FindAimedTarget(const FVector& ViewLocation, const FVector& ViewDirection) const
{
	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(GetWorld(), Targets);

	const float MinCos = FMath::Cos(FMath::DegreesToRadians(Settings.AimHalfAngle));
	const FVector OwnLocation = GetOwner()->GetActorLocation();

	UIkkiTargetableComponent* Best = nullptr;
	float BestDistance = Settings.Range;
	for (UIkkiTargetableComponent* Target : Targets)
	{
		if (Target->GetOwner() == GetOwner())
		{
			continue;
		}

		const FVector TargetLocation = Target->GetTargetLocation();
		const float Distance = FVector::Dist(OwnLocation, TargetLocation);
		const FVector ToTarget = (TargetLocation - ViewLocation).GetSafeNormal();
		if (Distance <= BestDistance && FVector::DotProduct(ToTarget, ViewDirection) >= MinCos)
		{
			Best = Target;
			BestDistance = Distance;
		}
	}
	return Best;
}
