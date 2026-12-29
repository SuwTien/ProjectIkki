#include "Supply/IkkiConditionComponent.h"

#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Net/UnrealNetwork.h"
#include "Skills/IkkiFluxComponent.h"
#include "Supply/IkkiAircraftCondition.h"
#include "Supply/IkkiSupplyRules.h"
#include "World/IkkiLandingPad.h"

namespace
{
	/** Écriture sur le disque de temps en temps (coupure, plantage), en s ; et toujours en quittant la map. */
	constexpr float ConditionSaveInterval = 10.f;

	/** La vie et le bouclier remontent par petits pas, en s : peu d'envois sur le réseau. */
	constexpr float ConditionRegenInterval = 1.f;

	/** Munitions minimales après avoir été abattu : sans crédits, on n'est jamais désarmé pour de bon. */
	constexpr float ConditionRespawnAmmo = 0.25f;

	/** Attente de la réponse du serveur après un rachat, en s : sans elle, l'ancienne vie reviendrait dans la fenêtre. */
	constexpr double ConditionPurchaseHold = 1.0;

	UIkkiAircraftCondition* GetStoredCondition(const UActorComponent& Component)
	{
		const UWorld* World = Component.GetWorld();
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<UIkkiAircraftCondition>() : nullptr;
	}
}

UIkkiConditionComponent::UIkkiConditionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiConditionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UIkkiConditionComponent, bRestored, COND_OwnerOnly);
}

void UIkkiConditionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Regenerate(DeltaTime);
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}
	if (!bSent)
	{
		// Classe connue = le serveur a appliqué l'équipement : les maximums sont les bons.
		const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
		if (Loadout && !Loadout->GetAircraftClasses().IsEmpty())
		{
			Restore();
		}
		return;
	}
	if (!bRestored)
	{
		return;
	}
	Record();
	TimeToSave -= DeltaTime;
	if (TimeToSave <= 0.f)
	{
		TimeToSave = ConditionSaveInterval;
		GetStoredCondition(*this)->Save();
	}
}

void UIkkiConditionComponent::Regenerate(float DeltaTime)
{
	if (!GetOwner()->HasAuthority() || !bRestored)
	{
		return;
	}
	TimeToRegenerate += DeltaTime;
	if (TimeToRegenerate < ConditionRegenInterval)
	{
		return;
	}
	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	const UIkkiSupplyRules* Rules = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSupplyRules>();
	if (Health && Loadout && Rules)
	{
		const FString Classes = Loadout->GetAircraftClasses();
		Health->Regenerate(Rules->Get(EIkkiSupply::Health, Classes).Recharge * TimeToRegenerate, Rules->Get(EIkkiSupply::Shield, Classes).Recharge * TimeToRegenerate);
	}
	TimeToRegenerate = 0.f;
}

void UIkkiConditionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// L'état a été noté à la dernière image. bSent : seulement chez le pilote.
	if (bSent && bRestored)
	{
		if (UIkkiAircraftCondition* Condition = GetStoredCondition(*this))
		{
			Condition->Save();
		}
	}
	if (UIkkiAircraftCondition* Condition = BoughtHandle.IsValid() ? GetStoredCondition(*this) : nullptr)
	{
		Condition->OnBought.Remove(BoughtHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void UIkkiConditionComponent::Restore()
{
	UIkkiAircraftCondition* Condition = GetStoredCondition(*this);
	if (!Condition)
	{
		return;
	}
	bSent = true;
	BoughtHandle = Condition->OnBought.AddUObject(this, &UIkkiConditionComponent::ApplyPurchase);
	TimeToSave = ConditionSaveInterval;
	if (UIkkiCannonComponent* Cannon = GetOwner()->FindComponentByClass<UIkkiCannonComponent>())
	{
		Cannon->Ammo.SetRatio(Condition->GetRatio(EIkkiSupply::Cannon));
	}
	if (UIkkiMissileLauncherComponent* Launcher = GetOwner()->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Launcher->Ammo.SetRatio(Condition->GetRatio(EIkkiSupply::Missile));
	}
	ServerRestore(Condition->GetRatio(EIkkiSupply::Health), Condition->GetRatio(EIkkiSupply::Shield), Condition->GetRatio(EIkkiSupply::Flux));
}

void UIkkiConditionComponent::ServerRestore_Implementation(float HealthRatio, float ShieldRatio, float FluxRatio)
{
	// Une seule fois par map : ce n'est pas un moyen de se soigner en vol.
	if (bRestored)
	{
		return;
	}
	if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->RestoreRatios(HealthRatio, ShieldRatio);
	}
	if (UIkkiFluxComponent* Flux = GetOwner()->FindComponentByClass<UIkkiFluxComponent>())
	{
		Flux->RestoreRatio(FluxRatio);
	}
	bRestored = true;
	GetOwner()->ForceNetUpdate();
}

void UIkkiConditionComponent::ApplyPurchase()
{
	const UIkkiAircraftCondition* Condition = GetStoredCondition(*this);
	const UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (!Condition || !bRestored || (Health && Health->IsDead()))
	{
		return;
	}
	EnsureAmmo(Condition->GetRatio(EIkkiSupply::Cannon), Condition->GetRatio(EIkkiSupply::Missile));
	VitalsHeldUntil = GetWorld()->GetTimeSeconds() + ConditionPurchaseHold;
	ServerResupply(Condition->GetRatio(EIkkiSupply::Health), Condition->GetRatio(EIkkiSupply::Shield), Condition->GetRatio(EIkkiSupply::Flux));
}

void UIkkiConditionComponent::ServerResupply_Implementation(float HealthRatio, float ShieldRatio, float FluxRatio)
{
	if (!bRestored || !AIkkiLandingPad::IsParkedOnPad(*GetOwner()))
	{
		return;
	}
	if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->RestoreRatios(FMath::Max(HealthRatio, Health->GetHealthRatio()), FMath::Max(ShieldRatio, Health->GetHullShieldRatio()));
	}
	if (UIkkiFluxComponent* Flux = GetOwner()->FindComponentByClass<UIkkiFluxComponent>())
	{
		Flux->RestoreRatio(FMath::Max(FluxRatio, Flux->GetFlux() / FMath::Max(1.f, Flux->GetMaxFlux())));
	}
}

void UIkkiConditionComponent::Record()
{
	UIkkiAircraftCondition* Condition = GetStoredCondition(*this);
	const UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (!Condition || !Health)
	{
		return;
	}
	const bool bDead = Health->IsDead();
	if (bWasDead && !bDead)
	{
		EnsureAmmo(ConditionRespawnAmmo, ConditionRespawnAmmo);
	}
	bWasDead = bDead;

	// Abattu : noté comme à la réapparition (vie et bouclier pleins), au cas où l'on quitte juste avant.
	if (GetWorld()->GetTimeSeconds() >= VitalsHeldUntil)
	{
		Condition->SetRatio(EIkkiSupply::Health, bDead ? 1.f : Health->GetHealthRatio());
		Condition->SetRatio(EIkkiSupply::Shield, bDead ? 1.f : Health->GetHullShieldRatio());
		if (const UIkkiFluxComponent* Flux = GetOwner()->FindComponentByClass<UIkkiFluxComponent>())
		{
			Condition->SetRatio(EIkkiSupply::Flux, Flux->GetFlux() / FMath::Max(1.f, Flux->GetMaxFlux()));
		}
	}
	if (const UIkkiCannonComponent* Cannon = GetOwner()->FindComponentByClass<UIkkiCannonComponent>())
	{
		Condition->SetRatio(EIkkiSupply::Cannon, Cannon->Ammo.GetRatio());
	}
	if (const UIkkiMissileLauncherComponent* Launcher = GetOwner()->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Condition->SetRatio(EIkkiSupply::Missile, Launcher->Ammo.GetRatio());
	}
}

void UIkkiConditionComponent::EnsureAmmo(float MinCannon, float MinMissile)
{
	auto Ensure = [](FIkkiAmmo& Ammo, float MinRatio)
	{
		if (Ammo.GetRatio() < MinRatio)
		{
			Ammo.SetRatio(MinRatio);
		}
	};
	if (UIkkiCannonComponent* Cannon = GetOwner()->FindComponentByClass<UIkkiCannonComponent>())
	{
		Ensure(Cannon->Ammo, MinCannon);
	}
	if (UIkkiMissileLauncherComponent* Launcher = GetOwner()->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Ensure(Launcher->Ammo, MinMissile);
	}
}
