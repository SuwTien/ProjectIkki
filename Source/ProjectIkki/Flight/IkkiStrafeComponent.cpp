#include "Flight/IkkiStrafeComponent.h"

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

void UIkkiStrafeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	LateralSpeed = FMath::FInterpConstantTo(LateralSpeed, Input * Settings.StrafeSpeed, DeltaTime, Settings.StrafeAcceleration);
}
