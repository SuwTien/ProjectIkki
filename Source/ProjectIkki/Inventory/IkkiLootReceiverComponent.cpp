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
	for (const FName& ItemId : Items)
	{
		const FIkkiItemDefinition* Item = Catalog->Find(ItemId);
		if (!Item)
		{
			continue;
		}
		Parts.Add(Inventory->AddItem(ItemId) ? Item->Name : FString::Printf(TEXT("%s perdu (sac plein)"), *Item->Name));
	}
	Message = FString::Join(Parts, TEXT(", "));
	MessageTime = GetWorld()->GetTimeSeconds();
}

FString UIkkiLootReceiverComponent::GetRecentMessage() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - MessageTime < LootMessageDuration ? Message : FString();
}
