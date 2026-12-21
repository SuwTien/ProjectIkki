#include "Inventory/IkkiLoadoutComponent.h"

#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Net/UnrealNetwork.h"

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
	ServerSetLoadout(Requested);
}

void UIkkiLoadoutComponent::ServerSetLoadout_Implementation(const FIkkiLoadout& Requested)
{
	const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this);
	constexpr int32 SlotCount = static_cast<int32>(EIkkiItemType::Count);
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
	if (const UIkkiItemCatalog* Catalog = GetLoadoutSubsystem<UIkkiItemCatalog>(*this))
	{
		for (const FName& Id : Loadout.Equipped)
		{
			if (const FIkkiItemDefinition* Item = Catalog->Find(Id))
			{
				IkkiItemEffects::Apply(*Item, Stats);
			}
		}
	}

	AActor* OwningActor = GetOwner();
	if (UIkkiFlightComponent* Flight = OwningActor->FindComponentByClass<UIkkiFlightComponent>())
	{
		Flight->Settings.SlowSpeed = BaseFlight.SlowSpeed * Stats.SpeedFactor;
		Flight->Settings.NormalSpeed = BaseFlight.NormalSpeed * Stats.SpeedFactor;
		Flight->Settings.FastSpeed = BaseFlight.FastSpeed * Stats.SpeedFactor;
	}
	if (UIkkiHealthComponent* Health = OwningActor->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->SetMaxHealth(BaseMaxHealth + Stats.BonusHealth);
	}
	if (UIkkiCannonComponent* Cannon = OwningActor->FindComponentByClass<UIkkiCannonComponent>())
	{
		Cannon->Settings.Damage = Stats.CannonDamage >= 0.f ? Stats.CannonDamage : BaseCannonDamage;
	}
	if (UIkkiMissileLauncherComponent* Launcher = OwningActor->FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		Launcher->Settings.Damage = Stats.MissileDamage >= 0.f ? Stats.MissileDamage : BaseMissileDamage;
	}
	if (UIkkiAimComponent* Aim = OwningActor->FindComponentByClass<UIkkiAimComponent>())
	{
		Aim->Settings.Range = BaseRange * Stats.RangeFactor;
	}
}
