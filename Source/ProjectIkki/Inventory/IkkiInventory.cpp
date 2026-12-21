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
	return !Slot.bEquipment || (static_cast<int32>(Item->Type) == Slot.Index && Item->FitsClass(AircraftClass));
}

void UIkkiInventory::SetAircraftClass(TCHAR NewClass)
{
	if (!IkkiAircraftClass::IsValid(NewClass) || NewClass == AircraftClass)
	{
		return;
	}
	AircraftClass = NewClass;

	// L'équipement d'une autre classe est démonté vers le sac ; sac plein = il reste monté mais sans effet.
	for (int32 Type = 0; Type < EquipmentCount; ++Type)
	{
		FIkkiSlotRef Ref;
		Ref.bEquipment = true;
		Ref.Index = Type;
		const FIkkiItemDefinition* Item = GetItem(Ref);
		const int32 FreeSlot = FindEmptyBagSlot();
		if (Item && !Item->FitsClass(AircraftClass) && FreeSlot != INDEX_NONE)
		{
			Swap(Equipped[Type], Bag[FreeSlot]);
		}
	}
	Save();
	OnChanged.Broadcast();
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
		return;
	}
	if (!Saved->AircraftClass.IsEmpty() && IkkiAircraftClass::IsValid(Saved->AircraftClass[0]))
	{
		AircraftClass = Saved->AircraftClass[0];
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
}

void UIkkiInventory::Save() const
{
	UIkkiInventorySave* Saved = Cast<UIkkiInventorySave>(UGameplayStatics::CreateSaveGameObject(UIkkiInventorySave::StaticClass()));
	Saved->Bag = Bag;
	Saved->Equipped = Equipped;
	Saved->AircraftClass = FString::Chr(AircraftClass);
	UGameplayStatics::SaveGameToSlot(Saved, InventorySlotName, 0);
}
