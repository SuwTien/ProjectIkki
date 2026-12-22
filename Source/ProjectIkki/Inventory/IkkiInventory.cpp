#include "Inventory/IkkiInventory.h"

#include "Characters/IkkiCharacterRoster.h"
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
	Super::Initialize(Collection);

	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiInventory::Reload);
}

void UIkkiInventory::Reload()
{
	Load();
	OnChanged.Broadcast();
}

FName& UIkkiInventory::At(const FIkkiSlotRef& Slot)
{
	return Slot.bEquipment ? Equipped[Slot.Index] : Bag[Slot.Index];
}

FName UIkkiInventory::Get(const FIkkiSlotRef& Slot) const
{
	const TArray<FName>& List = Slot.bEquipment ? Equipped : Bag;
	return List.IsValidIndex(Slot.Index) ? List[Slot.Index] : NAME_None;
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
	return !Slot.bEquipment || (static_cast<int32>(Item->Type) == Slot.Index && FitsAircraft(*Item));
}

const FIkkiItemDefinition* UIkkiInventory::GetEquipped(EIkkiItemType Type) const
{
	FIkkiSlotRef Ref;
	Ref.bEquipment = true;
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
	return Slot.bEquipment && Slot.Index == static_cast<int32>(EIkkiItemType::Armor);
}

void UIkkiInventory::UnequipUnfitItems()
{
	for (int32 Type = 0; Type < EquipmentCount; ++Type)
	{
		const FIkkiItemDefinition* Item = GetItem({ true, Type });
		const int32 FreeSlot = FindEmptyBagSlot();
		if (Item && !FitsAircraft(*Item) && FreeSlot != INDEX_NONE)
		{
			SwapSlots({ true, Type }, { false, FreeSlot });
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
		const FIkkiItemDefinition* Item = GetItem({ false, Index });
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
		SwapSlots({ false, Chosen }, { true, static_cast<int32>(EIkkiItemType::Armor) });
		UnequipUnfitItems();
		Save();
	}
}

int32 UIkkiInventory::FindEmptyBagSlot() const
{
	return Bag.IndexOfByKey(NAME_None);
}

bool UIkkiInventory::Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To, bool bArmorChangeAllowed)
{
	const TArray<FName>& FromList = From.bEquipment ? Equipped : Bag;
	const TArray<FName>& ToList = To.bEquipment ? Equipped : Bag;
	if (!FromList.IsValidIndex(From.Index) || !ToList.IsValidIndex(To.Index) || (From.bEquipment == To.bEquipment && From.Index == To.Index))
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
	if (!From.bEquipment && !To.bEquipment && Get(From) == Get(To) && IsStackable(Get(From)))
	{
		const int32 Moved = FMath::Min(GetCount(From), MaxStack - GetCount(To));
		SetCount(To, GetCount(To) + Moved);
		SetCount(From, GetCount(From) - Moved);
	}
	else
	{
		SwapSlots(From, To);
	}
	if (bArmorChange)
	{
		UnequipUnfitItems();
	}
	Save();
	OnChanged.Broadcast();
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
		BagCounts[Index] = 1;
		Bag[Index++] = Item.Id;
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
	Bag.Init(NAME_None, BagSize);
	BagCounts.Init(0, BagSize);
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
	for (int32 Index = 0; Index < FMath::Min(BagSize, Saved->Bag.Num()); ++Index)
	{
		Bag[Index] = Saved->Bag[Index];
		BagCounts[Index] = Saved->BagCounts.IsValidIndex(Index) ? Saved->BagCounts[Index] : 1;
	}
	for (int32 Index = 0; Index < FMath::Min(EquipmentCount, Saved->Equipped.Num()); ++Index)
	{
		Equipped[Index] = Saved->Equipped[Index];
	}

	// Objets retirés des listes : leur case se vide.
	const UIkkiItemCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiItemCatalog>();
	for (TArray<FName>* List : { &Bag, &Equipped })
	{
		for (FName& Id : *List)
		{
			if (!Id.IsNone() && !Catalog->Find(Id))
			{
				Id = NAME_None;
			}
		}
	}
	Credits = Saved->Credits >= 0 ? Saved->Credits : InventoryStartingCredits;

	// Ancienne sauvegarde (classe choisie par bouton) : on monte une armure de cette classe.
	const TCHAR OldClass = Saved->AircraftClass.IsEmpty() ? IkkiAircraftClass::Default : Saved->AircraftClass[0];
	EnsureArmorMounted(OldClass);
}

void UIkkiInventory::Save() const
{
	UIkkiInventorySave* Saved = Cast<UIkkiInventorySave>(UGameplayStatics::CreateSaveGameObject(UIkkiInventorySave::StaticClass()));
	Saved->Bag = Bag;
	Saved->BagCounts = BagCounts;
	Saved->Equipped = Equipped;
	Saved->Credits = Credits;
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Inventory);
}
