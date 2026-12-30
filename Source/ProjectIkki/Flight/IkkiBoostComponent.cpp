#include "Flight/IkkiBoostComponent.h"

#include "Combat/IkkiTurretComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Skills/IkkiSkillComponent.h"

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

void UIkkiBoostComponent::SetSettings(const FIkkiBoostSettings& NewSettings)
{
	const float Ratio = GetReserveRatio();
	Settings = NewSettings;
	Reserve = Ratio * Settings.MaxReserve;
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

	bBlocked = UIkkiTurretComponent::IsTurretOn(GetOwner()) || UIkkiSkillComponent::IsDomeOn(GetOwner()) || UIkkiLandingComponent::IsLanding(GetOwner());
	if (IsBoosting())
	{
		Reserve = FMath::Max(0.f, Reserve - DeltaTime);
		TimeSinceBoost = 0.f;
		bExhausted = Reserve <= 0.f;
		return;
	}

	TimeSinceBoost += DeltaTime;
	if (TimeSinceBoost >= Settings.RechargeDelay)
	{
		Reserve = FMath::Min(Settings.MaxReserve, Reserve + Settings.RechargeRate * DeltaTime);
	}
	// Réserve vidée : bloqué jusqu'au seuil de reprise (par défaut la recharge complète).
	if (bExhausted && Reserve >= Settings.MaxReserve * FMath::Clamp(Settings.RestartFraction, 0.f, 1.f))
	{
		bExhausted = false;
	}
}
