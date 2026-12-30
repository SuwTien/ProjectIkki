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
#include "Flight/IkkiRollComponent.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiShipSheets.h"
#include "Mastery/IkkiMasteries.h"
#include "Net/UnrealNetwork.h"
#include "Progression/IkkiProgression.h"
#include "Skills/IkkiSkillOwnership.h"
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
	if (const UIkkiRollComponent* Roll = OwningActor->FindComponentByClass<UIkkiRollComponent>())
	{
		BaseRoll = Roll->Settings;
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
	if (const UIkkiMasteries* Masteries = GetLoadoutSubsystem<UIkkiMasteries>(*this))
	{
		Requested.Masteries = Masteries->GetLevels();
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

const FIkkiItemDefinition* UIkkiLoadoutComponent::FindEquipped(EIkkiItemType Type) const
{
	const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this);
	const int32 Index = static_cast<int32>(Type);
	return Catalog && Loadout.Equipped.IsValidIndex(Index) ? Catalog->Find(Loadout.Equipped[Index].Id) : nullptr;
}

int32 UIkkiLoadoutComponent::GetSkillRank(FName SkillId) const
{
	const int32 Index = Loadout.SkillIds.IndexOfByKey(SkillId);
	return Loadout.SkillRanks.IsValidIndex(Index) ? Loadout.SkillRanks[Index] : 0;
}
