#include "Flight/IkkiStrafeComponent.h"

#include "Flight/IkkiBoostComponent.h"
#include "GameFramework/Actor.h"

UIkkiStrafeComponent::UIkkiStrafeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiStrafeComponent::SetStrafeInput(float Direction)
{
	Input = FMath::Clamp(Direction, -1.f, 1.f);
}

void UIkkiStrafeComponent::ResetStrafe()
{
	LateralSpeed = 0.f;
}

void UIkkiStrafeComponent::BeginPlay()
{
	Super::BeginPlay();

	Boost = GetOwner()->FindComponentByClass<UIkkiBoostComponent>();
}

void UIkkiStrafeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float BoostFactor = Boost.IsValid() && Boost->IsBoosting() ? Settings.BoostStrafeFactor : 1.f;
	LateralSpeed = FMath::FInterpConstantTo(LateralSpeed, Input * Settings.StrafeSpeed * BoostFactor, DeltaTime, Settings.StrafeAcceleration);
}
