// Suite de UIkkiInventory : les vaisseaux achetés (hangar), chacun avec ses pièces.
#include "Inventory/IkkiInventory.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventorySave.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgression.h"

namespace
{
	constexpr int32 ShipSlotIndex = static_cast<int32>(EIkkiItemType::Ship);
}

FName UIkkiInventory::GetCurrentShipId() const
{
	return Equipped[ShipSlotIndex];
}

FIkkiOwnedShip* UIkkiInventory::FindShip(FName ShipId)
{
	return Ships.FindByPredicate([ShipId](const FIkkiOwnedShip& Ship) { return Ship.Id == ShipId; });
}

bool UIkkiInventory::OwnsShip(FName ShipId) const
{
	return const_cast<UIkkiInventory*>(this)->FindShip(ShipId) != nullptr;
}

const TArray<FName>& UIkkiInventory::GetShipParts(FName ShipId) const
{
	const FIkkiOwnedShip* Ship = const_cast<UIkkiInventory*>(this)->FindShip(ShipId);
	return Ship && ShipId != GetCurrentShipId() ? Ship->Equipped : Equipped;
}

bool UIkkiInventory::HasLevelFor(const FIkkiItemDefinition& Ship) const
{
	const UIkkiProgression* Progression = GetGameInstance()->GetSubsystem<UIkkiProgression>();
	return Progression && Progression->GetLevel() >= Ship.Level;
}

bool UIkkiInventory::PilotShip(FName ShipId)
{
	const FIkkiOwnedShip* Ship = FindShip(ShipId);
	if (!Ship || ShipId == GetCurrentShipId())
	{
		return false;
	}
	StoreCurrentShip();
	Equipped = Ship->Equipped;
	Save();
	OnChanged.Broadcast();
	return true;
}

UIkkiInventory::EBuyResult UIkkiInventory::BuyShip(const FIkkiItemDefinition& Ship)
{
	if (OwnsShip(Ship.Id))
	{
		return EBuyResult::AlreadyOwned;
	}
	if (!HasLevelFor(Ship))
	{
		return EBuyResult::LevelTooLow;
	}
	if (Credits < Ship.Price)
	{
		return EBuyResult::NotEnoughCredits;
	}
	Credits -= Ship.Price;
	FitStandardParts(AddShip(Ship.Id), Ship);
	Save();
	OnChanged.Broadcast();
	return EBuyResult::Bought;
}

FIkkiOwnedShip& UIkkiInventory::AddShip(FName ShipId)
{
	FIkkiOwnedShip& Ship = Ships.AddDefaulted_GetRef();
	Ship.Id = ShipId;
	Ship.Equipped.Init(NAME_None, IkkiEquipmentSlotCount);
	Ship.Equipped[ShipSlotIndex] = ShipId;
	return Ship;
}

void UIkkiInventory::FitStandardParts(FIkkiOwnedShip& Ship, const FIkkiItemDefinition& Definition) const
{
	const FString Classes = IkkiAircraftClass::FromShip(Definition);
	for (const FIkkiItemDefinition& Item : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->GetAll())
	{
		const int32 Type = static_cast<int32>(Item.Type);
		if (Type < IkkiEquipmentSlotCount && Ship.Equipped[Type].IsNone() && Item.Level <= Definition.Level && Item.FitsClass(Classes))
		{
			Ship.Equipped[Type] = Item.Id;
		}
	}
}

void UIkkiInventory::FitPartsFromBag(FIkkiOwnedShip& Ship, const FIkkiItemDefinition& Definition)
{
	const FString Classes = IkkiAircraftClass::FromShip(Definition);
	for (int32 Index = 0; Index < BagSize; ++Index)
	{
		const FIkkiItemDefinition* Item = GetItem({ EIkkiSlotPlace::Bag, Index });
		const int32 Type = Item ? static_cast<int32>(Item->Type) : IkkiEquipmentSlotCount;
		if (Type < IkkiEquipmentSlotCount && Ship.Equipped[Type].IsNone() && Item->FitsClass(Classes))
		{
			Ship.Equipped[Type] = Item->Id;
			Bag.Set(Index, NAME_None, 0);
		}
	}
}

void UIkkiInventory::StoreCurrentShip()
{
	if (FIkkiOwnedShip* Current = FindShip(GetCurrentShipId()))
	{
		Current->Equipped = Equipped;
	}
}

void UIkkiInventory::LoadShips(const UIkkiInventorySave* Saved)
{
	const UIkkiItemCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>();
	Ships.Reset();
	if (Saved)
	{
		for (const FIkkiOwnedShip& SavedShip : Saved->Ships)
		{
			const FIkkiItemDefinition* Definition = Catalog->Find(SavedShip.Id);
			if (!Definition || Definition->Type != EIkkiItemType::Ship || OwnsShip(SavedShip.Id))
			{
				continue; // Vaisseau retiré de la liste.
			}
			FIkkiOwnedShip& Ship = AddShip(SavedShip.Id);
			for (int32 Type = 0; Type < FMath::Min(IkkiEquipmentSlotCount, SavedShip.Equipped.Num()); ++Type)
			{
				if (Type != ShipSlotIndex && Catalog->Find(SavedShip.Equipped[Type]))
				{
					Ship.Equipped[Type] = SavedShip.Equipped[Type];
				}
			}
		}
	}

	// Le vaisseau piloté : celui de la sauvegarde (dans les anciennes, c'était l'armure montée).
	const FName CurrentId = GetCurrentShipId();
	if (!CurrentId.IsNone() && !OwnsShip(CurrentId))
	{
		AddShip(CurrentId);
	}
	StoreCurrentShip();
	const bool bConverted = ConvertShipsInBag();

	if (CurrentId.IsNone())
	{
		const TCHAR WantedClass = Saved && !Saved->AircraftClass.IsEmpty() ? Saved->AircraftClass[0] : IkkiAircraftClass::Default;
		MountFirstShip(WantedClass);
	}
	if (bConverted || CurrentId.IsNone())
	{
		Save();
	}
}

bool UIkkiInventory::ConvertShipsInBag()
{
	TArray<FName> NewShips;
	bool bFound = false;
	for (int32 Index = 0; Index < BagSize; ++Index)
	{
		const FIkkiItemDefinition* Item = GetItem({ EIkkiSlotPlace::Bag, Index });
		if (!Item || Item->Type != EIkkiItemType::Ship)
		{
			continue;
		}
		bFound = true;
		Bag.Set(Index, NAME_None, 0);
		if (OwnsShip(Item->Id))
		{
			Credits += GetSellPrice(*Item); // En double : remboursé au prix de revente.
			continue;
		}
		AddShip(Item->Id);
		NewShips.Add(Item->Id);
	}
	// Chaque nouveau vaisseau prend dans le sac les pièces de sa classe.
	for (const FName ShipId : NewShips)
	{
		FitPartsFromBag(*FindShip(ShipId), *GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(ShipId));
	}
	return bFound;
}

void UIkkiInventory::MountFirstShip(TCHAR WantedClass)
{
	const UIkkiItemCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>();
	if (Ships.IsEmpty())
	{
		// Le premier vaisseau est offert, au premier niveau de la classe voulue.
		const FIkkiItemDefinition* Gift = Catalog->GetAll().FindByPredicate([WantedClass](const FIkkiItemDefinition& Item)
		{
			return Item.Type == EIkkiItemType::Ship && Item.Level <= 1 && Item.FitsClass(FString::Chr(WantedClass));
		});
		if (!Gift)
		{
			return;
		}
		FitPartsFromBag(AddShip(Gift->Id), *Gift);
	}
	const FIkkiOwnedShip* First = Ships.FindByPredicate([Catalog, WantedClass](const FIkkiOwnedShip& Ship)
	{
		return Catalog->Find(Ship.Id)->FitsClass(FString::Chr(WantedClass));
	});
	for (const FName PartId : Equipped)
	{
		if (!PartId.IsNone())
		{
			Bag.Add(PartId, 1); // Pièce restée montée sans vaisseau.
		}
	}
	Equipped = First ? First->Equipped : Ships[0].Equipped;
}
