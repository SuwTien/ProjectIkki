#include "Inventory/IkkiLoadoutComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Net/UnrealNetwork.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiSkillOwnership.h"
#include "Supply/IkkiSupplyRules.h"
#include "UI/NameTags/IkkiNameTagComponent.h"
#include "World/IkkiLandingPad.h"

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
	if (const UIkkiBoostComponent* Boost = OwningActor->FindComponentByClass<UIkkiBoostComponent>())
	{
		BaseBoost = Boost->Settings;
	}
	if (const UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		BaseCannon = Cannon->Settings;
	}
	if (const UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		BaseMissile = Launcher->Settings;
	}
	if (const UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		BaseAim = Aim->Settings;
	}

	// L'équipement a pu arriver du serveur avant BeginPlay.
	if (Loadout.Equipped.Num() > 0)
	{
		ApplyLoadout();
	}
}

void UIkkiLoadoutComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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

	// Une fois : envoyer l'équipement. Il ne change pas en vol, donc rien à renvoyer quand le sac change (butin).
	SetComponentTickEnabled(false);
	// Renvoyer à chaque niveau gagné ou point placé.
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
	Requested.Equipped = Inventory->GetEquippedItems();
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
	// En vol, l'avion et ses pièces restent ceux du départ. Posé sur un pad, les pièces changent, jamais le vaisseau (Ced).
	// Niveau, points et compétences suivent toujours.
	FIkkiLoadout Allowed = Requested;
	const bool bSameShip = Requested.GetShipId() == Loadout.GetShipId();
	if (!Loadout.GetShipId().IsNone() && !(bSameShip && AIkkiLandingPad::IsParkedOnPad(*GetOwner())))
	{
		Allowed.Equipped = Loadout.Equipped;
	}
	Loadout = IkkiLoadoutCheck::Validate(Allowed, *GameInstance);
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
	// Moteur et armes montés ; sans pièce, les réglages de base restent.
	FIkkiFlightSettings FlightSettings = BaseFlight;
	FIkkiBoostSettings BoostSettings = BaseBoost;
	FIkkiCannonSettings CannonSettings = BaseCannon;
	FIkkiMissileSettings MissileSettings = BaseMissile;
	FIkkiAimSettings AimSettings = BaseAim;
	if (const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this))
	{
		Bonuses = IkkiItemBonusMath::SumEquipment(*Catalog->GetGameInstance(), Loadout.Equipped);
		for (const FIkkiItemInstance& Part : Loadout.Equipped)
		{
			if (const FIkkiItemDefinition* Item = Catalog->Find(Part.Id))
			{
				IkkiItemEffects::Apply(*Item, Stats);
				if (Item->Type == EIkkiItemType::Cannon)
				{
					IkkiItemEffects::SetWeapon(*Item, CannonSettings);
				}
				else if (Item->Type == EIkkiItemType::Missile)
				{
					IkkiItemEffects::SetWeapon(*Item, MissileSettings);
				}
				else if (Item->Type == EIkkiItemType::Engine)
				{
					IkkiItemEffects::SetEngine(*Item, FlightSettings, BoostSettings);
				}
				else if (Item->Type == EIkkiItemType::Electronics)
				{
					IkkiItemEffects::SetRadar(*Item, AimSettings);
				}
				else if (Item->Type == EIkkiItemType::Ship)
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

	// Fiche de l'avion et bonus des pièces : ils multiplient les vitesses et les maniabilités du moteur.
	const FIkkiShipSheet& Sheet = GetShipSheet();
	const float SpeedFactor = (Sheet.Speed + Bonuses.Aircraft.Get(EIkkiBonusStat::Speed)) / 100.f;
	const float HandlingFactor = (Sheet.Handling + Bonuses.Aircraft.Get(EIkkiBonusStat::Handling)) / 100.f;

	// Réact et précision de l'avion et du pilote s'ajoutent à celles de l'arme.
	const UIkkiProgressionRules* Rules = GetLoadoutSubsystem<UIkkiProgressionRules>(*this);
	const FIkkiStatDefinition FireRateStat = Rules ? Rules->GetStat(EIkkiStat::FireRate) : FIkkiStatDefinition();
	const float FireRate = GetStatValue(EIkkiStat::FireRate);
	const float Precision = GetStatValue(EIkkiStat::Precision);
	IkkiItemEffects::AddWeaponBonuses(FireRate, FireRateStat, Precision, Bonuses.Cannon, CannonSettings);
	IkkiItemEffects::AddWeaponBonuses(FireRate, FireRateStat, Precision, Bonuses.Missile, MissileSettings);

	AActor* OwningActor = GetOwner();
	if (UIkkiFlightComponent* Flight = OwningActor->FindComponentByClass<UIkkiFlightComponent>())
	{
		// Seulement ce que l'équipement change : les réglages du joueur (souris) restent.
		Flight->Settings.SlowSpeed = FlightSettings.SlowSpeed * SpeedFactor;
		Flight->Settings.NormalSpeed = FlightSettings.NormalSpeed * SpeedFactor;
		Flight->Settings.FastSpeed = FlightSettings.FastSpeed * SpeedFactor;
		Flight->Settings.Acceleration = BaseFlight.Acceleration * 100.f / Sheet.Weight;
		Flight->Settings.SlowTurnRate = FlightSettings.SlowTurnRate * HandlingFactor;
		Flight->Settings.NormalTurnRate = FlightSettings.NormalTurnRate * HandlingFactor;
		Flight->Settings.FastTurnRate = FlightSettings.FastTurnRate * HandlingFactor;
		Flight->Settings.BoostTurnRate = FlightSettings.BoostTurnRate * HandlingFactor;
		Flight->Settings.TurnHeaviness = Sheet.Heaviness / 100.f;
	}
	if (UIkkiBoostComponent* Boost = OwningActor->FindComponentByClass<UIkkiBoostComponent>())
	{
		BoostSettings.BoostSpeed *= SpeedFactor;
		Boost->SetSettings(BoostSettings);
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
		Cannon->Settings = CannonSettings;
		Cannon->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Cannon));
	}
	if (UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Launcher->Settings = MissileSettings;
		Launcher->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Missile));
	}
	if (UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		IkkiItemEffects::AddRadarBonus(Bonuses.Aircraft.Get(EIkkiBonusStat::Range), AimSettings);
		AimSettings.AimHalfAngle = CannonSettings.AimHalfAngle; // Le cercle à l'écran est celui du canon.
		Aim->Settings = AimSettings;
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
	return (Sheets ? Sheets->GetStatValue(Loadout.GetShipId(), Stat, Points) : 0.f) + Bonuses.Aircraft.Get(Stat);
}

int32 UIkkiLoadoutComponent::GetSkillRank(FName SkillId) const
{
	const int32 Index = Loadout.SkillIds.IndexOfByKey(SkillId);
	return Loadout.SkillRanks.IsValidIndex(Index) ? Loadout.SkillRanks[Index] : 0;
}
