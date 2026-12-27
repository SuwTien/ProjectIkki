#include "Inventory/IkkiLoadoutComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Net/UnrealNetwork.h"
#include "Progression/IkkiProgression.h"
#include "Skills/IkkiSkillOwnership.h"
#include "Supply/IkkiSupplyRules.h"
#include "UI/NameTags/IkkiNameTagComponent.h"

namespace
{
	template <typename TSubsystem>
	TSubsystem* GetLoadoutSubsystem(const UActorComponent& Component)
	{
		const UWorld* World = Component.GetWorld();
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		return GameInstance ? GameInstance->GetSubsystem<TSubsystem>() : nullptr;
	}
}

UIkkiLoadoutComponent::UIkkiLoadoutComponent()
{
	SetIsReplicatedByDefault(true);
	// Le tick attend seulement que l'avion soit piloté ici, pour envoyer l'équipement une fois.
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiLoadoutComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiLoadoutComponent, Loadout);
}

void UIkkiLoadoutComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* OwningActor = GetOwner();
	if (const UIkkiFlightComponent* Flight = OwningActor->FindComponentByClass<UIkkiFlightComponent>())
	{
		BaseFlight = Flight->Settings;
	}
	if (const UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		BaseCannonDamage = Cannon->Settings.Damage;
		BaseFireInterval = Cannon->Settings.FireInterval;
	}
	if (const UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		BaseMissileDamage = Launcher->Settings.Damage;
		BaseMissileCooldown = Launcher->Settings.Cooldown;
	}
	if (const UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		BaseRange = Aim->Settings.Range;
	}

	// L'équipement a pu arriver du serveur avant BeginPlay.
	if (Loadout.Equipped.Num() > 0)
	{
		ApplyLoadout();
	}
}

void UIkkiLoadoutComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (InventoryChangedHandle.IsValid())
	{
		if (UIkkiInventory* Inventory = GetLoadoutSubsystem<UIkkiInventory>(*this))
		{
			Inventory->OnChanged.Remove(InventoryChangedHandle);
		}
		InventoryChangedHandle.Reset();
	}
	if (ProgressionChangedHandle.IsValid())
	{
		if (UIkkiProgression* Progression = GetLoadoutSubsystem<UIkkiProgression>(*this))
		{
			Progression->OnChanged.Remove(ProgressionChangedHandle);
		}
		ProgressionChangedHandle.Reset();
	}
	if (SkillsChangedHandle.IsValid())
	{
		if (UIkkiSkillOwnership* Owned = GetLoadoutSubsystem<UIkkiSkillOwnership>(*this))
		{
			Owned->OnChanged.Remove(SkillsChangedHandle);
		}
		SkillsChangedHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void UIkkiLoadoutComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}

	// Une fois : envoyer l'équipement, puis le renvoyer à chaque changement d'inventaire (touche I en vol).
	SetComponentTickEnabled(false);
	if (UIkkiInventory* Inventory = GetLoadoutSubsystem<UIkkiInventory>(*this))
	{
		InventoryChangedHandle = Inventory->OnChanged.AddUObject(this, &UIkkiLoadoutComponent::SendLocalLoadout);
	}
	// Et à chaque niveau gagné ou point placé.
	if (UIkkiProgression* Progression = GetLoadoutSubsystem<UIkkiProgression>(*this))
	{
		ProgressionChangedHandle = Progression->OnChanged.AddUObject(this, &UIkkiLoadoutComponent::SendLocalLoadout);
	}
	// Et à chaque compétence achetée.
	if (UIkkiSkillOwnership* Owned = GetLoadoutSubsystem<UIkkiSkillOwnership>(*this))
	{
		SkillsChangedHandle = Owned->OnChanged.AddUObject(this, &UIkkiLoadoutComponent::SendLocalLoadout);
	}
	SendLocalLoadout();
}

void UIkkiLoadoutComponent::SendLocalLoadout()
{
	const UIkkiInventory* Inventory = GetLoadoutSubsystem<UIkkiInventory>(*this);
	if (!Inventory)
	{
		return;
	}
	FIkkiLoadout Requested; // La classe sera déduite du vaisseau par le serveur.
	Requested.Equipped = Inventory->GetEquippedIds();
	// Progression (gardée sur le PC) : niveau et points du pilote.
	if (const UIkkiProgression* Progression = GetLoadoutSubsystem<UIkkiProgression>(*this))
	{
		Requested.PilotLevel = Progression->GetLevel();
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			Requested.StatPoints.Add(Progression->GetStatPoints(static_cast<EIkkiStat>(Index)));
		}
	}
	if (const UIkkiSkillOwnership* Owned = GetLoadoutSubsystem<UIkkiSkillOwnership>(*this))
	{
		Owned->GetOwned(Inventory->GetAircraftClasses(), Requested.SkillIds, Requested.SkillRanks);
	}
	ServerSetLoadout(Requested);
}

void UIkkiLoadoutComponent::ServerSetLoadout_Implementation(const FIkkiLoadout& Requested)
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	if (!GameInstance)
	{
		return;
	}
	Loadout = IkkiLoadoutCheck::Validate(Requested, *GameInstance);
	ApplyLoadout(); // Le serveur ne reçoit pas OnRep.
}

void UIkkiLoadoutComponent::OnRep_Loadout()
{
	if (HasBegunPlay())
	{
		ApplyLoadout();
	}
}

void UIkkiLoadoutComponent::ApplyLoadout()
{
	FIkkiLoadoutStats Stats;
	FName HullId; // Avion nommé par le vaisseau, et sa teinte.
	FLinearColor HullTint = FLinearColor::White;
	if (const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this))
	{
		for (const FName& Id : Loadout.Equipped)
		{
			if (const FIkkiItemDefinition* Item = Catalog->Find(Id))
			{
				IkkiItemEffects::Apply(*Item, Stats);
				if (Item->Type == EIkkiItemType::Ship)
				{
					HullId = Item->Hull;
					HullTint = Item->Tint;
				}
			}
		}
	}

	// Réserves de munitions de cette classe (Ravitaillement.csv).
	const UIkkiSupplyRules* Supplies = GetLoadoutSubsystem<UIkkiSupplyRules>(*this);
	auto GetSupplyMax = [this, Supplies](EIkkiSupply Supply) { return Supplies ? Supplies->Get(Supply, GetAircraftClasses()).Maximum : 0; };

	// Fiche de l'avion ; les bonus de vitesse de l'avion et du moteur s'additionnent.
	const FIkkiShipSheet& Sheet = GetShipSheet();
	const float SpeedFactor = FMath::Max(0.2f, Stats.SpeedFactor + (Sheet.Speed - 100.f) / 100.f);
	const float HandlingFactor = Sheet.Handling / 100.f;
	const float RateFactor = FMath::Max(0.2f, 1.f + GetStatValue(EIkkiStat::FireRate) / 100.f);

	AActor* OwningActor = GetOwner();
	if (UIkkiFlightComponent* Flight = OwningActor->FindComponentByClass<UIkkiFlightComponent>())
	{
		Flight->Settings.SlowSpeed = BaseFlight.SlowSpeed * SpeedFactor;
		Flight->Settings.NormalSpeed = BaseFlight.NormalSpeed * SpeedFactor;
		Flight->Settings.FastSpeed = BaseFlight.FastSpeed * SpeedFactor;
		Flight->Settings.Acceleration = BaseFlight.Acceleration * 100.f / Sheet.Weight;
		Flight->Settings.MaxYawRate = BaseFlight.MaxYawRate * HandlingFactor;
		Flight->Settings.MaxPitchRate = BaseFlight.MaxPitchRate * HandlingFactor;
	}
	if (UIkkiHullComponent* Hull = OwningActor->FindComponentByClass<UIkkiHullComponent>())
	{
		Hull->SetHull(HullId, HullTint);
	}
	if (UIkkiHealthComponent* Health = OwningActor->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->SetMaxHealth(GetStatValue(EIkkiStat::Health));
		Health->SetMaxHullShield(GetStatValue(EIkkiStat::Shield));
	}
	if (UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		Cannon->Settings.Damage = Stats.CannonDamage >= 0.f ? Stats.CannonDamage : BaseCannonDamage;
		Cannon->Settings.FireInterval = BaseFireInterval / RateFactor;
		Cannon->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Cannon));
	}
	if (UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Launcher->Settings.Damage = Stats.MissileDamage >= 0.f ? Stats.MissileDamage : BaseMissileDamage;
		Launcher->Settings.Cooldown = BaseMissileCooldown / RateFactor;
		Launcher->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Missile));
	}
	if (UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		Aim->Settings.Range = BaseRange * Stats.RangeFactor;
	}
	if (UIkkiNameTagComponent* NameTag = OwningActor->FindComponentByClass<UIkkiNameTagComponent>())
	{
		NameTag->SetLevel(Loadout.PilotLevel);
	}
}

const FIkkiShipSheet& UIkkiLoadoutComponent::GetShipSheet() const
{
	static const FIkkiShipSheet NoSheet;
	const UIkkiShipSheets* Sheets = GetLoadoutSubsystem<UIkkiShipSheets>(*this);
	return Sheets ? Sheets->Get(Loadout.GetShipId()) : NoSheet;
}

float UIkkiLoadoutComponent::GetStatValue(EIkkiStat Stat) const
{
	const UIkkiShipSheets* Sheets = GetLoadoutSubsystem<UIkkiShipSheets>(*this);
	const int32 Index = static_cast<int32>(Stat);
	const int32 Points = Loadout.StatPoints.IsValidIndex(Index) ? Loadout.StatPoints[Index] : 0;
	return Sheets ? Sheets->GetStatValue(Loadout.GetShipId(), Stat, Points) : 0.f;
}

int32 UIkkiLoadoutComponent::GetSkillRank(FName SkillId) const
{
	const int32 Index = Loadout.SkillIds.IndexOfByKey(SkillId);
	return Loadout.SkillRanks.IsValidIndex(Index) ? Loadout.SkillRanks[Index] : 0;
}
