#include "Inventory/IkkiInventory.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Inventory/IkkiChest.h"
#include "Inventory/IkkiInventorySave.h"
#include "Inventory/IkkiItemCatalog.h"

namespace
{
	constexpr int32 EquipmentCount = IkkiEquipmentSlotCount;
	constexpr int32 InventoryStartingCredits = 1000;
}

void UIkkiInventory::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UIkkiItemCatalog>();
	Collection.InitializeDependency<UIkkiCharacterRoster>();
	Collection.InitializeDependency<UIkkiChest>();
	Super::Initialize(Collection);

	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiInventory::Reload);
}

void UIkkiInventory::Reload()
{
	Load();
	OnChanged.Broadcast();
}

const FIkkiItemDefinition* UIkkiInventory::GetItem(const FIkkiSlotRef& Slot) const
{
	const FName Id = Get(Slot);
	// Un objet retiré des listes disparaît simplement de la case.
	return Id.IsNone() ? nullptr : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->Find(Id);
}

bool UIkkiInventory::CanPlace(const FIkkiItemDefinition* Item, const FIkkiSlotRef& Slot) const
{
	if (!Item)
	{
		return true; // Une case vide va partout.
	}
	if (Item->Type == EIkkiItemType::Ship)
	{
		return false; // Il se choisit au hangar (PilotShip).
	}
	return !Slot.IsEquipment() || (static_cast<int32>(Item->Type) == Slot.Index && FitsAircraft(*Item));
}

const FIkkiItemDefinition* UIkkiInventory::GetEquipped(EIkkiItemType Type) const
{
	FIkkiSlotRef Ref;
	Ref.Place = EIkkiSlotPlace::Equipment;
	Ref.Index = static_cast<int32>(Type);
	return GetItem(Ref);
}

FString UIkkiInventory::GetAircraftClasses() const
{
	const FIkkiItemDefinition* Ship = GetEquipped(EIkkiItemType::Ship);
	return Ship ? IkkiAircraftClass::FromShip(*Ship) : FString();
}

bool UIkkiInventory::FitsAircraft(const FIkkiItemDefinition& Item) const
{
	return Item.FitsClass(GetAircraftClasses());
}

bool UIkkiInventory::Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To)
{
	if (!IsValidSlot(From) || !IsValidSlot(To) || From == To)
	{
		return false;
	}

	// Un vaisseau ne se déplace pas comme une pièce ; un reste du coffre part au hangar.
	const FIkkiItemDefinition* Carried = GetItem(From);
	if (Carried && Carried->Type == EIkkiItemType::Ship)
	{
		return Transfer(From);
	}

	// Échange : chaque objet doit être accepté par la case où il arrive.
	if (!CanPlace(GetItem(From), To) || !CanPlace(GetItem(To), From))
	{
		return false;
	}
	// Deux piles du même matériau : on les réunit (jusqu'à MaxStack).
	const FName ItemId = Get(From);
	if (ItemId == Get(To) && Bag.IsStackable(ItemId))
	{
		const int32 Moved = FMath::Min(GetCount(From), FIkkiItemBag::MaxStack - GetCount(To));
		Set(To, ItemId, GetCount(To) + Moved);
		Set(From, ItemId, GetCount(From) - Moved);
	}
	else
	{
		SwapSlots(From, To);
	}
	SaveSlots(From, To);
	return true;
}

void UIkkiInventory::FillWithStarterItems()
{
	// Pour essayer : un exemplaire de chaque objet du jeu dans le sac (les vaisseaux, eux, s'achètent).
	int32 Index = 0;
	for (const FIkkiItemDefinition& Item : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->GetAll())
	{
		if (Index >= BagSize)
		{
			break;
		}
		if (Item.Type != EIkkiItemType::Ship)
		{
			Bag.Set(Index++, Item.Id, 1);
		}
	}
}

void UIkkiInventory::AddCredits(int32 Amount)
{
	Credits = FMath::Max(0, Credits + Amount);
	Save();
	OnChanged.Broadcast();
}

UIkkiInventory::EBuyResult UIkkiInventory::Buy(const FIkkiItemDefinition& Item)
{
	if (Item.Type == EIkkiItemType::Ship)
	{
		return BuyShip(Item);
	}
	if (Credits < Item.Price)
	{
		return EBuyResult::NotEnoughCredits;
	}
	if (!HasRoomFor(Item.Id, 1))
	{
		return EBuyResult::BagFull;
	}
	Credits -= Item.Price;
	AddItem(Item.Id); // Enregistre et prévient.
	return EBuyResult::Bought;
}

void UIkkiInventory::Load()
{
	const UIkkiItemCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>();
	Bag.Init(Catalog, BagSize);
	Equipped.Init(NAME_None, EquipmentCount);
	SoldItems.Reset();

	const UIkkiInventorySave* Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadSave<UIkkiInventorySave>(IkkiCharacterSaves::Inventory);
	if (!Saved)
	{
		Credits = InventoryStartingCredits;
		FillWithStarterItems();
		LoadShips(nullptr);
		return;
	}
	Bag.Load(Saved->Bag, Saved->BagCounts);
	for (int32 Index = 0; Index < FMath::Min(EquipmentCount, Saved->Equipped.Num()); ++Index)
	{
		// Objet retiré des listes : sa case se vide.
		Equipped[Index] = Catalog->Find(Saved->Equipped[Index]) ? Saved->Equipped[Index] : FName();
	}
	Credits = Saved->Credits >= 0 ? Saved->Credits : InventoryStartingCredits;
	LoadShips(Saved);
}

void UIkkiInventory::Save()
{
	StoreCurrentShip();
	UIkkiInventorySave* Saved = Cast<UIkkiInventorySave>(UGameplayStatics::CreateSaveGameObject(UIkkiInventorySave::StaticClass()));
	Saved->Bag = Bag.GetIds();
	Saved->BagCounts = Bag.GetCounts();
	Saved->Equipped = Equipped;
	Saved->Ships = Ships;
	Saved->CurrentShip = CurrentShip;
	Saved->Credits = Credits;
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Inventory);
}
