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
	return Equipped[ShipSlotIndex].Id;
}

int32 UIkkiInventory::FindShip(FName ShipId) const
{
	return Ships.IndexOfByPredicate([ShipId](const FIkkiOwnedShip& Ship) { return Ship.Id == ShipId; });
}

int32 UIkkiInventory::CountShips(FName ShipId) const
{
	int32 Count = 0;
	for (const FIkkiOwnedShip& Ship : Ships)
	{
		Count += Ship.Id == ShipId ? 1 : 0;
	}
	return Count;
}

TArray<FIkkiItemInstance> UIkkiInventory::GetShipParts(int32 ShipIndex) const
{
	return Ships.IsValidIndex(ShipIndex) && ShipIndex != CurrentShip ? Ships[ShipIndex].GetParts() : Equipped;
}

bool UIkkiInventory::HasLevelFor(const FIkkiItemDefinition& Item) const
{
	const UIkkiProgression* Progression = GetGameInstance()->GetSubsystem<UIkkiProgression>();
	return Progression && Progression->GetLevel() >= Item.Level;
}

bool UIkkiInventory::PilotShip(int32 ShipIndex)
{
	if (!Ships.IsValidIndex(ShipIndex) || ShipIndex == CurrentShip)
	{
		return false;
	}
	StoreCurrentShip();
	CurrentShip = ShipIndex;
	Equipped = Ships[ShipIndex].GetParts();
	Save();
	OnChanged.Broadcast();
	return true;
}

UIkkiInventory::EBuyResult UIkkiInventory::BuyShip(const FIkkiItemDefinition& Ship)
{
	if (FindShip(Ship.Id) != INDEX_NONE)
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

FIkkiOwnedShip& UIkkiInventory::AddShip(const FIkkiItemInstance& Ship)
{
	FIkkiOwnedShip& Owned = Ships.AddDefaulted_GetRef();
	Owned.Id = Ship.Id;
	Owned.SetPart(ShipSlotIndex, Ship);
	return Owned;
}

void UIkkiInventory::FitStandardParts(FIkkiOwnedShip& Ship, const FIkkiItemDefinition& Definition) const
{
	const FString Classes = IkkiAircraftClass::FromShip(Definition);
	const FIkkiItemDefinition* Best[IkkiEquipmentSlotCount] = {};
	for (const FIkkiItemDefinition& Item : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->GetAll())
	{
		const int32 Type = static_cast<int32>(Item.Type);
		if (Type < IkkiEquipmentSlotCount && Item.Level <= Definition.Level && Item.FitsClass(Classes) && (!Best[Type] || Item.Level > Best[Type]->Level))
		{
			Best[Type] = &Item;
		}
	}
	for (int32 Type = 0; Type < IkkiEquipmentSlotCount; ++Type)
	{
		if (Best[Type] && Ship.Equipped[Type].IsNone())
		{
			Ship.SetPart(Type, Best[Type]->Id);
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
			Ship.SetPart(Type, Bag.GetInstance(Index));
			Bag.Set(Index, FIkkiItemInstance(), 0);
		}
	}
}

void UIkkiInventory::StoreCurrentShip()
{
	if (Ships.IsValidIndex(CurrentShip))
	{
		Ships[CurrentShip].SetParts(Equipped);
	}
}

void UIkkiInventory::LoadShips(const UIkkiInventorySave* Saved)
{
	const UIkkiItemCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>();
	Ships.Reset();
	CurrentShip = INDEX_NONE;
	const FName CurrentId = GetCurrentShipId();
	if (Saved)
	{
		for (int32 SavedIndex = 0; SavedIndex < Saved->Ships.Num(); ++SavedIndex)
		{
			const FIkkiOwnedShip& SavedShip = Saved->Ships[SavedIndex];
			const FIkkiItemDefinition* Definition = Catalog->Find(SavedShip.Id);
			if (!Definition || Definition->Type != EIkkiItemType::Ship)
			{
				continue; // Vaisseau retiré de la liste.
			}
			FIkkiOwnedShip& Ship = AddShip(FIkkiItemInstance(SavedShip.Id, SavedShip.GetPart(ShipSlotIndex).Bonuses));
			if (SavedIndex == Saved->CurrentShip && SavedShip.Id == CurrentId)
			{
				CurrentShip = Ships.Num() - 1;
			}
			for (int32 Type = 0; Type < FMath::Min(IkkiEquipmentSlotCount, SavedShip.Equipped.Num()); ++Type)
			{
				if (Type != ShipSlotIndex && Catalog->Find(SavedShip.Equipped[Type]))
				{
					Ship.SetPart(Type, SavedShip.GetPart(Type));
				}
			}
		}
	}

	// Le vaisseau piloté : celui de la sauvegarde (dans les anciennes, c'était l'armure montée).
	if (!CurrentId.IsNone() && CurrentShip == INDEX_NONE)
	{
		CurrentShip = FindShip(CurrentId);
		if (CurrentShip == INDEX_NONE)
		{
			AddShip(Equipped[ShipSlotIndex]);
			CurrentShip = Ships.Num() - 1;
		}
	}
	StoreCurrentShip();
	const bool bReplaced = ReplaceMisfitParts();
	const bool bConverted = ConvertShipsInBag();

	if (CurrentId.IsNone())
	{
		const TCHAR WantedClass = Saved && !Saved->AircraftClass.IsEmpty() ? Saved->AircraftClass[0] : IkkiAircraftClass::Default;
		MountFirstShip(WantedClass);
	}
	if (bReplaced || bConverted || CurrentId.IsNone())
	{
		Save();
	}
}

bool UIkkiInventory::ReplaceMisfitParts()
{
	const UIkkiItemCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>();
	bool bReplaced = false;
	for (FIkkiOwnedShip& Ship : Ships)
	{
		const FIkkiItemDefinition& Definition = *Catalog->Find(Ship.Id);
		const FString Classes = IkkiAircraftClass::FromShip(Definition);
		bool bMissing = false;
		for (int32 Type = 0; Type < IkkiEquipmentSlotCount; ++Type)
		{
			const FIkkiItemInstance Mounted = Ship.GetPart(Type);
			const FIkkiItemDefinition* Part = Catalog->Find(Mounted.Id);
			if (Part && !Part->FitsClass(Classes) && Bag.Add(Mounted, 1) == 0)
			{
				Ship.SetPart(Type, FIkkiItemInstance());
				bMissing = true;
			}
		}
		if (bMissing)
		{
			FitStandardParts(Ship, Definition);
			bReplaced = true;
		}
	}
	if (Ships.IsValidIndex(CurrentShip))
	{
		Equipped = Ships[CurrentShip].GetParts();
	}
	return bReplaced;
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
		Bag.Set(Index, FIkkiItemInstance(), 0);
		if (FindShip(Item->Id) != INDEX_NONE)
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
		FitPartsFromBag(Ships[FindShip(ShipId)], *GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(ShipId));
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
		// Avec les pièces du sac (ancienne sauvegarde), puis celles de base là où il en manque.
		FIkkiOwnedShip& GiftShip = AddShip(Gift->Id);
		FitPartsFromBag(GiftShip, *Gift);
		FitStandardParts(GiftShip, *Gift);
	}
	const int32 First = Ships.IndexOfByPredicate([Catalog, WantedClass](const FIkkiOwnedShip& Ship)
	{
		return Catalog->Find(Ship.Id)->FitsClass(FString::Chr(WantedClass));
	});
	for (const FIkkiItemInstance& Part : Equipped)
	{
		if (!Part.IsNone())
		{
			Bag.Add(Part, 1); // Pièce restée montée sans vaisseau.
		}
	}
	CurrentShip = FMath::Max(0, First);
	Equipped = Ships[CurrentShip].GetParts();
}
