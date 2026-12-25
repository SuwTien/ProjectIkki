#include "Combat/IkkiCrashDamageComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Actor.h"
#include "World/IkkiTerrainComponent.h"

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
	// Le sol seulement : pas les colonnes ni les murs invisibles de la zone.
	if (Frontal < Settings.MinFrontal || !Cast<UIkkiTerrainComponent>(Hit.GetComponent()))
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
