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
#include "Net/UnrealNetwork.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiSkillCatalog.h"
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
	if (const UIkkiHealthComponent* Health = OwningActor->FindComponentByClass<UIkkiHealthComponent>())
	{
		BaseMaxHealth = Health->MaxHealth;
	}
	if (const UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		BaseCannonDamage = Cannon->Settings.Damage;
	}
	if (const UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		BaseMissileDamage = Launcher->Settings.Damage;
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
	FIkkiLoadout Requested; // La classe sera déduite de l'armure par le serveur.
	Requested.Equipped = Inventory->GetEquippedIds();
	// Progression (gardée sur le PC) : niveau de la classe et points de l'armure montée.
	if (const UIkkiProgression* Progression = GetLoadoutSubsystem<UIkkiProgression>(*this))
	{
		const FName ArmorId = Requested.Equipped.IsValidIndex(static_cast<int32>(EIkkiItemType::Armor)) ? Requested.Equipped[static_cast<int32>(EIkkiItemType::Armor)] : NAME_None;
		Requested.ClassLevel = Progression->GetLevel(Inventory->GetAircraftClass());
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			Requested.StatPoints.Add(Progression->GetStatPoints(ArmorId, static_cast<EIkkiStat>(Index)));
		}
	}
	if (const UIkkiSkillOwnership* Owned = GetLoadoutSubsystem<UIkkiSkillOwnership>(*this))
	{
		Owned->GetOwned(Inventory->GetAircraftClass(), Requested.SkillIds, Requested.SkillRanks);
	}
	ServerSetLoadout(Requested);
}

void UIkkiLoadoutComponent::ServerSetLoadout_Implementation(const FIkkiLoadout& Requested)
{
	const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this);
	constexpr int32 SlotCount = IkkiEquipmentSlotCount;
	auto FindInSlot = [Catalog, &Requested](int32 Type) -> const FIkkiItemDefinition*
	{
		const FIkkiItemDefinition* Item = Catalog && Requested.Equipped.IsValidIndex(Type) ? Catalog->Find(Requested.Equipped[Type]) : nullptr;
		return Item && static_cast<int32>(Item->Type) == Type ? Item : nullptr;
	};

	// Le serveur ne garde que ce qui est permis : la classe vient de l'armure, le reste doit aller avec.
	const FIkkiItemDefinition* Armor = FindInSlot(static_cast<int32>(EIkkiItemType::Armor));
	const TCHAR Class = Armor ? IkkiAircraftClass::FromArmor(*Armor) : 0;

	FIkkiLoadout Checked;
	Checked.AircraftClass = static_cast<uint8>(Class);
	Checked.Equipped.Init(NAME_None, SlotCount);
	for (int32 Type = 0; Type < SlotCount; ++Type)
	{
		const FIkkiItemDefinition* Item = FindInSlot(Type);
		if (Item && (Item == Armor || Item->FitsClass(Class)))
		{
			Checked.Equipped[Type] = Item->Id;
		}
	}
	// Progression : dans les limites des règles (niveau maximum, points gagnés à ce niveau).
	const UIkkiProgressionRules* Rules = GetLoadoutSubsystem<UIkkiProgressionRules>(*this);
	const int32 MaxLevel = Rules ? Rules->GetMaxLevel() : 1;
	Checked.ClassLevel = FMath::Clamp(Requested.ClassLevel, 1, MaxLevel);
	const int32 MaxPoints = Rules ? Rules->GetPointsAtLevel(Checked.ClassLevel) : 0;
	int32 TotalPoints = 0;
	Checked.StatPoints.Init(0, IkkiStatCount);
	for (int32 Index = 0; Index < IkkiStatCount && Requested.StatPoints.IsValidIndex(Index); ++Index)
	{
		Checked.StatPoints[Index] = FMath::Max(0, Requested.StatPoints[Index]);
		TotalPoints += Checked.StatPoints[Index];
	}
	if (TotalPoints > MaxPoints)
	{
		Checked.StatPoints.Init(0, IkkiStatCount);
	}
	// Compétences : un rang qui existe, de la classe, dont le niveau requis est atteint.
	const UIkkiSkillCatalog* SkillCatalog = GetLoadoutSubsystem<UIkkiSkillCatalog>(*this);
	for (int32 Index = 0; SkillCatalog && Index < Requested.SkillIds.Num() && Requested.SkillRanks.IsValidIndex(Index); ++Index)
	{
		const int32 Rank = Requested.SkillRanks[Index];
		const FIkkiSkillDefinition* Skill = Rank > 0 ? SkillCatalog->FindRank(Requested.SkillIds[Index], Rank) : nullptr;
		if (Skill && Skill->Rank == Rank && Skill->Level <= Checked.ClassLevel && Skill->FitsClass(Class))
		{
			Checked.SkillIds.Add(Skill->Id);
			Checked.SkillRanks.Add(Rank);
		}
	}
	Loadout = Checked;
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
	FName HullId; // Avion nommé par l'armure montée.
	if (const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this))
	{
		for (const FName& Id : Loadout.Equipped)
		{
			if (const FIkkiItemDefinition* Item = Catalog->Find(Id))
			{
				IkkiItemEffects::Apply(*Item, Stats);
				if (Item->Type == EIkkiItemType::Armor)
				{
					HullId = Item->Hull;
				}
			}
		}
	}

	// Bouclier et réserves de munitions de cette classe (Ravitaillement.csv).
	const UIkkiSupplyRules* Supplies = GetLoadoutSubsystem<UIkkiSupplyRules>(*this);
	auto GetSupplyMax = [this, Supplies](EIkkiSupply Supply) { return Supplies ? Supplies->Get(Supply, GetAircraftClass()).Maximum : 0; };

	AActor* OwningActor = GetOwner();
	if (UIkkiFlightComponent* Flight = OwningActor->FindComponentByClass<UIkkiFlightComponent>())
	{
		Flight->Settings.SlowSpeed = BaseFlight.SlowSpeed * Stats.SpeedFactor;
		Flight->Settings.NormalSpeed = BaseFlight.NormalSpeed * Stats.SpeedFactor;
		Flight->Settings.FastSpeed = BaseFlight.FastSpeed * Stats.SpeedFactor;
	}
	if (UIkkiHullComponent* Hull = OwningActor->FindComponentByClass<UIkkiHullComponent>())
	{
		Hull->SetHull(HullId);
	}
	if (UIkkiHealthComponent* Health = OwningActor->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->SetMaxHealth(BaseMaxHealth + Stats.BonusHealth + GetStatValue(EIkkiStat::Health));
		Health->SetMaxHullShield(GetSupplyMax(EIkkiSupply::Shield));
	}
	if (UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		Cannon->Settings.Damage = Stats.CannonDamage >= 0.f ? Stats.CannonDamage : BaseCannonDamage;
		Cannon->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Cannon));
	}
	if (UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Launcher->Settings.Damage = Stats.MissileDamage >= 0.f ? Stats.MissileDamage : BaseMissileDamage;
		Launcher->Ammo.SetMax(GetSupplyMax(EIkkiSupply::Missile));
	}
	if (UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		Aim->Settings.Range = BaseRange * Stats.RangeFactor;
	}
	if (UIkkiNameTagComponent* NameTag = OwningActor->FindComponentByClass<UIkkiNameTagComponent>())
	{
		NameTag->SetLevel(Loadout.ClassLevel);
	}
}

float UIkkiLoadoutComponent::GetStatValue(EIkkiStat Stat) const
{
	const UIkkiProgressionRules* Rules = GetLoadoutSubsystem<UIkkiProgressionRules>(*this);
	const int32 Index = static_cast<int32>(Stat);
	return Rules && Loadout.StatPoints.IsValidIndex(Index) ? Rules->GetStatValue(GetAircraftClass(), Stat, Loadout.StatPoints[Index]) : 0.f;
}

int32 UIkkiLoadoutComponent::GetSkillRank(FName SkillId) const
{
	const int32 Index = Loadout.SkillIds.IndexOfByKey(SkillId);
	return Loadout.SkillRanks.IsValidIndex(Index) ? Loadout.SkillRanks[Index] : 0;
}
