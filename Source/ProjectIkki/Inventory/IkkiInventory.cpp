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
	return !Slot.IsEquipment() || (static_cast<int32>(Item->Type) == Slot.Index && FitsAircraft(*Item));
}

const FIkkiItemDefinition* UIkkiInventory::GetEquipped(EIkkiItemType Type) const
{
	FIkkiSlotRef Ref;
	Ref.Place = EIkkiSlotPlace::Equipment;
	Ref.Index = static_cast<int32>(Type);
	return GetItem(Ref);
}

TCHAR UIkkiInventory::GetAircraftClass() const
{
	const FIkkiItemDefinition* Armor = GetEquipped(EIkkiItemType::Armor);
	return Armor ? IkkiAircraftClass::FromArmor(*Armor) : 0;
}

bool UIkkiInventory::FitsAircraft(const FIkkiItemDefinition& Item) const
{
	return Item.Type == EIkkiItemType::Armor || Item.FitsClass(GetAircraftClass());
}

bool UIkkiInventory::IsArmorSlot(const FIkkiSlotRef& Slot)
{
	return Slot.IsEquipment() && Slot.Index == static_cast<int32>(EIkkiItemType::Armor);
}

void UIkkiInventory::UnequipUnfitItems()
{
	for (int32 Type = 0; Type < EquipmentCount; ++Type)
	{
		const FIkkiItemDefinition* Item = GetItem({ EIkkiSlotPlace::Equipment, Type });
		const int32 FreeSlot = Bag.FindEmpty();
		if (Item && !FitsAircraft(*Item) && FreeSlot != INDEX_NONE)
		{
			SwapSlots({ EIkkiSlotPlace::Equipment, Type }, { EIkkiSlotPlace::Bag, FreeSlot });
		}
	}
}

void UIkkiInventory::EnsureArmorMounted(TCHAR PreferredClass)
{
	if (GetEquipped(EIkkiItemType::Armor))
	{
		return;
	}
	// Une armure du sac, de préférence de la classe voulue.
	int32 Chosen = INDEX_NONE;
	for (int32 Index = 0; Index < BagSize; ++Index)
	{
		const FIkkiItemDefinition* Item = GetItem({ EIkkiSlotPlace::Bag, Index });
		if (!Item || Item->Type != EIkkiItemType::Armor)
		{
			continue;
		}
		if (Chosen == INDEX_NONE || IkkiAircraftClass::FromArmor(*Item) == PreferredClass)
		{
			Chosen = Index;
		}
		if (IkkiAircraftClass::FromArmor(*Item) == PreferredClass)
		{
			break;
		}
	}
	if (Chosen != INDEX_NONE)
	{
		SwapSlots({ EIkkiSlotPlace::Bag, Chosen }, { EIkkiSlotPlace::Equipment, static_cast<int32>(EIkkiItemType::Armor) });
		UnequipUnfitItems();
		Save();
	}
}

bool UIkkiInventory::Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To, bool bArmorChangeAllowed)
{
	if (!IsValidSlot(From) || !IsValidSlot(To) || From == To)
	{
		return false;
	}

	// L'armure donne la classe : elle ne se change qu'au hangar, et contre une autre armure (jamais de case vide).
	const bool bArmorChange = IsArmorSlot(From) || IsArmorSlot(To);
	if (bArmorChange && (!bArmorChangeAllowed || !GetItem(From) || !GetItem(To)))
	{
		return false;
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
	if (bArmorChange)
	{
		UnequipUnfitItems();
	}
	SaveSlots(From, To);
	return true;
}

void UIkkiInventory::FillWithStarterItems()
{
	// Pour essayer : un exemplaire de chaque objet du jeu dans le sac.
	int32 Index = 0;
	for (const FIkkiItemDefinition& Item : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->GetAll())
	{
		if (Index >= BagSize)
		{
			break;
		}
		Bag.Set(Index++, Item.Id, 1);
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
		EnsureArmorMounted(IkkiAircraftClass::Default);
		return;
	}
	Bag.Load(Saved->Bag, Saved->BagCounts);
	for (int32 Index = 0; Index < FMath::Min(EquipmentCount, Saved->Equipped.Num()); ++Index)
	{
		// Objet retiré des listes : sa case se vide.
		Equipped[Index] = Catalog->Find(Saved->Equipped[Index]) ? Saved->Equipped[Index] : FName();
	}
	Credits = Saved->Credits >= 0 ? Saved->Credits : InventoryStartingCredits;

	// Ancienne sauvegarde (classe choisie par bouton) : on monte une armure de cette classe.
	const TCHAR OldClass = Saved->AircraftClass.IsEmpty() ? IkkiAircraftClass::Default : Saved->AircraftClass[0];
	EnsureArmorMounted(OldClass);
}

void UIkkiInventory::Save() const
{
	UIkkiInventorySave* Saved = Cast<UIkkiInventorySave>(UGameplayStatics::CreateSaveGameObject(UIkkiInventorySave::StaticClass()));
	Saved->Bag = Bag.GetIds();
	Saved->BagCounts = Bag.GetCounts();
	Saved->Equipped = Equipped;
	Saved->Credits = Credits;
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Inventory);
}
