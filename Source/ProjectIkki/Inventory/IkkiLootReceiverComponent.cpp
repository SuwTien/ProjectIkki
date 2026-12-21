#include "Inventory/IkkiLootReceiverComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"

namespace
{
	/** Durée d'affichage du message de butin, en secondes. */
	constexpr double LootMessageDuration = 4.0;
}

UIkkiLootReceiverComponent::UIkkiLootReceiverComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiLootReceiverComponent::ClientReceiveLoot_Implementation(int32 Credits, const TArray<FName>& Items)
{
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UIkkiInventory* Inventory = GameInstance ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	const UIkkiItemCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiItemCatalog>() : nullptr;
	if (!Inventory || !Catalog)
	{
		return;
	}

	TArray<FString> Parts;
	if (Credits > 0)
	{
		Inventory->AddCredits(Credits);
		Parts.Add(FString::Printf(TEXT("+%d cr\u00E9dits"), Credits));
	}
	// Même objet plusieurs fois (matériaux) : regroupé, « 3 x Ferraille ».
	TMap<FName, int32> Quantities;
	for (const FName& ItemId : Items)
	{
		++Quantities.FindOrAdd(ItemId);
	}
	for (const TPair<FName, int32>& Entry : Quantities)
	{
		const FIkkiItemDefinition* Item = Catalog->Find(Entry.Key);
		if (!Item)
		{
			continue;
		}
		const FString Label = Entry.Value > 1 ? FString::Printf(TEXT("%d x %s"), Entry.Value, *Item->Name) : Item->Name;
		Parts.Add(Inventory->AddItem(Entry.Key, Entry.Value) ? Label : FString::Printf(TEXT("%s perdu (sac plein)"), *Label));
	}
	Message = FString::Join(Parts, TEXT(", "));
	MessageTime = GetWorld()->GetTimeSeconds();
}

FString UIkkiLootReceiverComponent::GetRecentMessage() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - MessageTime < LootMessageDuration ? Message : FString();
}
