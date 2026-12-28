#include "Inventory/IkkiLootReceiverComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Inventory/IkkiAffixCatalog.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemBonusMath.h"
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
	const UIkkiAffixCatalog* Affixes = GameInstance ? GameInstance->GetSubsystem<UIkkiAffixCatalog>() : nullptr;
	if (!Inventory || !Catalog || !Affixes)
	{
		return;
	}

	TArray<FString> Parts;
	if (Credits > 0)
	{
		Inventory->AddCredits(Credits);
		Parts.Add(FString::Printf(TEXT("+%d cr\u00E9dits"), Credits));
	}
	auto AddToBag = [Inventory, &Parts](const FIkkiItemInstance& Found, int32 Quantity, const FString& Label)
	{
		Parts.Add(Inventory->AddItem(Found, Quantity) ? Label : FString::Printf(TEXT("%s perdu (sac plein)"), *Label));
	};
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
		if (Item->Type == EIkkiItemType::Material)
		{
			AddToBag(Entry.Key, Entry.Value, Entry.Value > 1 ? FString::Printf(TEXT("%d x %s"), Entry.Value, *Item->Name) : Item->Name);
			continue;
		}
		// Chaque pièce a son propre tirage de préfixe et de suffixe.
		for (int32 Copy = 0; Copy < Entry.Value; ++Copy)
		{
			const FIkkiItemInstance Found = Affixes->MakeItem(*Item, UIkkiAffixCatalog::GetLootSource());
			AddToBag(Found, 1, IkkiItemBonusMath::MakeName(GameInstance, *Item, Found.Bonuses));
		}
	}
	Message = FString::Join(Parts, TEXT(", "));
	MessageTime = GetWorld()->GetTimeSeconds();
}

FString UIkkiLootReceiverComponent::GetRecentMessage() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - MessageTime < LootMessageDuration ? Message : FString();
}
