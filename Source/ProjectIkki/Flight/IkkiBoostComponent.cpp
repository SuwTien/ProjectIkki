#include "Flight/IkkiBoostComponent.h"

UIkkiBoostComponent::UIkkiBoostComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiBoostComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetBoost();
}

void UIkkiBoostComponent::SetBoostHeld(bool bInHeld)
{
	bHeld = bInHeld;
}

float UIkkiBoostComponent::GetReserveRatio() const
{
	return Settings.MaxReserve > 0.f ? Reserve / Settings.MaxReserve : 0.f;
}

void UIkkiBoostComponent::ResetBoost()
{
	Reserve = Settings.MaxReserve;
	TimeSinceBoost = Settings.RechargeDelay;
}

void UIkkiBoostComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (IsBoosting())
	{
		Reserve = FMath::Max(0.f, Reserve - DeltaTime);
		TimeSinceBoost = 0.f;
		return;
	}

	TimeSinceBoost += DeltaTime;
	if (TimeSinceBoost >= Settings.RechargeDelay)
	{
		Reserve = FMath::Min(Settings.MaxReserve, Reserve + Settings.RechargeRate * DeltaTime);
	}
}
