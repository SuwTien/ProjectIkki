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
	if (!bHeld)
	{
		bExhausted = false;
	}
}

float UIkkiBoostComponent::GetReserveRatio() const
{
	return Settings.MaxReserve > 0.f ? Reserve / Settings.MaxReserve : 0.f;
}

void UIkkiBoostComponent::ResetBoost()
{
	Reserve = Settings.MaxReserve;
	TimeSinceBoost = Settings.RechargeDelay;
	bExhausted = false;
}

void UIkkiBoostComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (IsBoosting())
	{
		Reserve = FMath::Max(0.f, Reserve - DeltaTime);
		TimeSinceBoost = 0.f;
		// Sans ça, la recharge immédiate rallumait le boost à chaque image tant que la touche restait enfoncée.
		bExhausted = Reserve <= 0.f;
		return;
	}

	TimeSinceBoost += DeltaTime;
	if (TimeSinceBoost >= Settings.RechargeDelay)
	{
		Reserve = FMath::Min(Settings.MaxReserve, Reserve + Settings.RechargeRate * DeltaTime);
	}
	// Pas besoin d'attendre la réserve pleine ni de relâcher : le boost repart dès qu'il y a de quoi.
	if (bExhausted && Reserve >= FMath::Min(Settings.RestartReserve, Settings.MaxReserve))
	{
		bExhausted = false;
	}
}
