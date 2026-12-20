#include "Flight/IkkiGroundSkimComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"

UIkkiGroundSkimComponent::UIkkiGroundSkimComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

float UIkkiGroundSkimComponent::GetSpeedBonus() const
{
	const float Range = FMath::Max(Settings.NoBonusHeight - Settings.FullBonusHeight, 1.f);
	const float Factor = FMath::Clamp((Settings.NoBonusHeight - Height) / Range, 0.f, 1.f);
	return Settings.MaxSpeedBonus * Factor;
}

void UIkkiGroundSkimComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AActor* OwningActor = GetOwner();
	const FVector Start = OwningActor->GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, Settings.NoBonusHeight);

	FCollisionQueryParams Params(TEXT("IkkiGroundSkim"), false, OwningActor);
	FHitResult Hit;
	Height = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)
		? Hit.Distance
		: TNumericLimits<float>::Max();
}
