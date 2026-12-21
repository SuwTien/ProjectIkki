#include "Inventory/IkkiInventory.h"

#include "Inventory/IkkiInventorySave.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* const InventorySlotName = TEXT("IkkiInventory");
	constexpr int32 EquipmentCount = static_cast<int32>(EIkkiItemType::Count);
}

void UIkkiInventory::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UIkkiItemCatalog>();
	Super::Initialize(Collection);

	Bag.Init(NAME_None, BagSize);
	Equipped.Init(NAME_None, EquipmentCount);
	Load();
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

TArray<const FIkkiItemDefinition*> UIkkiInventory::GetOwnedArmors() const
{
	TArray<const FIkkiItemDefinition*> Armors;
	if (const FIkkiItemDefinition* Mounted = GetEquipped(EIkkiItemType::Armor))
	{
		Armors.Add(Mounted);
	}
	for (int32 Index = 0; Index < BagSize; ++Index)
	{
		const FIkkiItemDefinition* Item = GetItem({ false, Index });
		if (Item && Item->Type == EIkkiItemType::Armor)
		{
			Armors.Add(Item);
		}
	}
	return Armors;
}

void UIkkiInventory::EquipArmor(FName ArmorId)
{
	const int32 BagIndex = Bag.IndexOfByKey(ArmorId);
	const FIkkiItemDefinition* Armor = BagIndex == INDEX_NONE ? nullptr : GetItem({ false, BagIndex });
	if (!Armor || Armor->Type != EIkkiItemType::Armor)
	{
		return;
	}
	Swap(Bag[BagIndex], Equipped[static_cast<int32>(EIkkiItemType::Armor)]);
	UnequipUnfitItems();
	Save();
	OnChanged.Broadcast();
}

void UIkkiInventory::UnequipUnfitItems()
{
	for (int32 Type = 0; Type < EquipmentCount; ++Type)
	{
		const FIkkiItemDefinition* Item = GetItem({ true, Type });
		const int32 FreeSlot = FindEmptyBagSlot();
		if (Item && !FitsAircraft(*Item) && FreeSlot != INDEX_NONE)
		{
			Swap(Equipped[Type], Bag[FreeSlot]);
		}
	}
}

void UIkkiInventory::EnsureArmorMounted(TCHAR PreferredClass)
{
	if (GetEquipped(EIkkiItemType::Armor))
	{
		return;
	}
	const TArray<const FIkkiItemDefinition*> Armors = GetOwnedArmors();
	const FIkkiItemDefinition* const* Preferred = Armors.FindByPredicate([PreferredClass](const FIkkiItemDefinition* Armor)
	{
		return IkkiAircraftClass::FromArmor(*Armor) == PreferredClass;
	});
	if (Preferred || Armors.Num() > 0)
	{
		EquipArmor((Preferred ? *Preferred : Armors[0])->Id);
	}
}

int32 UIkkiInventory::FindEmptyBagSlot() const
{
	return Bag.IndexOfByKey(NAME_None);
}

bool UIkkiInventory::Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To)
{
	const TArray<FName>& FromList = From.bEquipment ? Equipped : Bag;
	const TArray<FName>& ToList = To.bEquipment ? Equipped : Bag;
	if (!FromList.IsValidIndex(From.Index) || !ToList.IsValidIndex(To.Index) || (From.bEquipment == To.bEquipment && From.Index == To.Index))
	{
		return false;
	}

	// L'armure donne la classe : elle ne se change qu'au hangar (EquipArmor), jamais en vol.
	constexpr int32 ArmorSlot = static_cast<int32>(EIkkiItemType::Armor);
	if ((From.bEquipment && From.Index == ArmorSlot) || (To.bEquipment && To.Index == ArmorSlot))
	{
		return false;
	}

	// Échange : chaque objet doit être accepté par la case où il arrive.
	if (!CanPlace(GetItem(From), To) || !CanPlace(GetItem(To), From))
	{
		return false;
	}
	Swap(At(From), At(To));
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
		Bag[Index++] = Item.Id;
	}
}

void UIkkiInventory::AddMissingCatalogItems()
{
	for (const FIkkiItemDefinition& Item : GetGameInstance()->GetSubsystem<UIkkiItemCatalog>()->GetAll())
	{
		const int32 FreeSlot = FindEmptyBagSlot();
		if (FreeSlot == INDEX_NONE)
		{
			return;
		}
		if (!Bag.Contains(Item.Id) && !Equipped.Contains(Item.Id))
		{
			Bag[FreeSlot] = Item.Id;
		}
	}
}

void UIkkiInventory::Load()
{
	const UIkkiInventorySave* Saved = Cast<UIkkiInventorySave>(UGameplayStatics::LoadGameFromSlot(InventorySlotName, 0));
	if (!Saved)
	{
		FillWithStarterItems();
		EnsureArmorMounted(IkkiAircraftClass::Default);
		return;
	}
	for (int32 Index = 0; Index < FMath::Min(BagSize, Saved->Bag.Num()); ++Index)
	{
		Bag[Index] = Saved->Bag[Index];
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
	AddMissingCatalogItems();

	// Ancienne sauvegarde (classe choisie par bouton) : on monte une armure de cette classe.
	const TCHAR OldClass = Saved->AircraftClass.IsEmpty() ? IkkiAircraftClass::Default : Saved->AircraftClass[0];
	EnsureArmorMounted(OldClass);
}

void UIkkiInventory::Save() const
{
	UIkkiInventorySave* Saved = Cast<UIkkiInventorySave>(UGameplayStatics::CreateSaveGameObject(UIkkiInventorySave::StaticClass()));
	Saved->Bag = Bag;
	Saved->Equipped = Equipped;
	UGameplayStatics::SaveGameToSlot(Saved, InventorySlotName, 0);
}
