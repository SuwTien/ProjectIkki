#include "UI/NameTags/IkkiNameTagComponent.h"

#include "Core/IkkiPlayerState.h"
#include "GameFramework/Pawn.h"
#include "UI/Kit/SIkkiIcon.h"
#include "UObject/UObjectIterator.h"

const AIkkiPlayerState* UIkkiNameTagComponent::GetPlayer() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Pawn->GetPlayerState<AIkkiPlayerState>() : nullptr;
}

FString UIkkiNameTagComponent::GetText() const
{
	const AIkkiPlayerState* Player = GetPlayer();
	const FString Name = Player ? Player->GetPlayerName() : DisplayName;
	return Name.IsEmpty() || Level <= 0 ? Name : Name + TEXT("  ") + SIkkiIcon::MakeLevelText(Level).ToString();
}

void UIkkiNameTagComponent::GetAll(const UWorld* World, TArray<const UIkkiNameTagComponent*>& OutTags)
{
	OutTags.Reset();
	for (TObjectIterator<UIkkiNameTagComponent> It; It; ++It)
	{
		if (It->GetWorld() == World && It->IsRegistered() && IsValid(It->GetOwner()) && !It->GetOwner()->IsHidden())
		{
			OutTags.Add(*It);
		}
	}
}
