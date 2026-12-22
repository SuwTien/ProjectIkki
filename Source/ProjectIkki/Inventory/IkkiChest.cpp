#include "Inventory/IkkiChest.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiChestSave.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* const ChestSlotName = TEXT("IkkiChest");
}

void UIkkiChest::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UIkkiItemCatalog>();
	Super::Initialize(Collection);

	Bag.Init(GetGameInstance()->GetSubsystem<UIkkiItemCatalog>(), Size);
	if (const UIkkiChestSave* Saved = Cast<UIkkiChestSave>(UGameplayStatics::LoadGameFromSlot(ChestSlotName, 0)))
	{
		Bag.Load(Saved->Items, Saved->Counts);
	}
}

void UIkkiChest::Save() const
{
	UIkkiChestSave* Saved = Cast<UIkkiChestSave>(UGameplayStatics::CreateSaveGameObject(UIkkiChestSave::StaticClass()));
	Saved->Items = Bag.GetIds();
	Saved->Counts = Bag.GetCounts();
	UGameplayStatics::SaveGameToSlot(Saved, ChestSlotName, 0);
}
