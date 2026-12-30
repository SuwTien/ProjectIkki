#include "Skills/IkkiFluxComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Jauge si la stat FLUX n'est pas réglée. */
	constexpr float FluxFallbackMax = 100.f;
}

UIkkiFluxComponent::UIkkiFluxComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiFluxComponent::BeginPlay()
{
	Super::BeginPlay();
	// Seul le serveur recharge et dépense.
	SetComponentTickEnabled(GetOwner()->HasAuthority());
}

void UIkkiFluxComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UIkkiFluxComponent, Flux, COND_OwnerOnly);
}

float UIkkiFluxComponent::GetMaxFlux() const
{
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	const float Max = Loadout ? Loadout->GetStatValue(EIkkiStat::Flux) : 0.f;
	return Max > 0.f ? Max : FluxFallbackMax;
}

void UIkkiFluxComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	if (!Loadout || Loadout->GetAircraftClasses().IsEmpty())
	{
		return;
	}
	const float Max = GetMaxFlux();
	if (!bFilled)
	{
		Flux = StartRatio * Max;
		bFilled = true;
		return;
	}
	Flux = FMath::Min(Max, Flux + Loadout->GetShipSheet().FluxRecharge * DeltaTime);
}

void UIkkiFluxComponent::RestoreRatio(float Ratio)
{
	StartRatio = FMath::Clamp(Ratio, 0.f, 1.f);
	if (bFilled)
	{
		Flux = StartRatio * GetMaxFlux();
	}
}

void UIkkiFluxComponent::Give(float Amount)
{
	Flux = FMath::Min(GetMaxFlux(), Flux + FMath::Max(0.f, Amount));
	GetOwner()->ForceNetUpdate();
}

bool UIkkiFluxComponent::TryConsume(float Amount)
{
	if (Amount > Flux)
	{
		return false;
	}
	Flux -= Amount;
	GetOwner()->ForceNetUpdate();
	return true;
}
