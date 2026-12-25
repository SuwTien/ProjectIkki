#include "Combat/IkkiCrashDamageComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Actor.h"
#include "World/IkkiZoneBoundsComponent.h"

namespace
{
	/** Le serveur accepte deux chocs un peu plus rapprochés que prévu : le réseau peut resserrer les annonces. */
	constexpr double CrashServerTolerance = 0.5;
}

UIkkiCrashDamageComponent::UIkkiCrashDamageComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiCrashDamageComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UIkkiFlightComponent* Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>())
	{
		Flight->OnImpact.AddUObject(this, &UIkkiCrashDamageComponent::HandleImpact);
	}
}

void UIkkiCrashDamageComponent::HandleImpact(const FHitResult& Hit, float Frontal)
{
	// Tout ce qui arrête l'avion compte, sauf les limites de la zone : on ne les voit pas venir.
	const UPrimitiveComponent* Obstacle = Hit.GetComponent();
	const bool bZoneLimit = Obstacle && Cast<UIkkiZoneBoundsComponent>(Obstacle->GetAttachParent());
	if (Frontal < Settings.MinFrontal || bZoneLimit)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bNewCrash = Now - LastContactTime > Settings.RepeatDelay;
	LastContactTime = Now;
	if (bNewCrash)
	{
		ServerReportCrash();
	}
}

void UIkkiCrashDamageComponent::ServerReportCrash_Implementation()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastCrashTime < Settings.RepeatDelay * CrashServerTolerance)
	{
		return;
	}
	LastCrashTime = Now;
	if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->ApplyRawDamage(Health->MaxHealth * Settings.HealthPart);
	}
}
