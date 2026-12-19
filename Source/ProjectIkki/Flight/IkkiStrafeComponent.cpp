#include "Flight/IkkiStrafeComponent.h"

UIkkiStrafeComponent::UIkkiStrafeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiStrafeComponent::SetStrafeInput(float Direction)
{
	Input = FMath::Clamp(Direction, -1.f, 1.f);
}

float UIkkiStrafeComponent::GetBankOffset() const
{
	if (Settings.StrafeSpeed <= 0.f)
	{
		return 0.f;
	}
	return (LateralSpeed / Settings.StrafeSpeed) * Settings.StrafeBankAngle;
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
