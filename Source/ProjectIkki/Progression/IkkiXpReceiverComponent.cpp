#include "Progression/IkkiXpReceiverComponent.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Progression/IkkiProgression.h"

namespace
{
	/** Durée d'affichage du message d'expérience, en secondes (plus long pour un niveau). */
	constexpr double XpMessageDuration = 3.0;
	constexpr double LevelUpMessageDuration = 5.0;
}

UIkkiXpReceiverComponent::UIkkiXpReceiverComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiXpReceiverComponent::GiveXp(AActor* Receiver, int32 Amount)
{
	UIkkiXpReceiverComponent* Component = Receiver ? Receiver->FindComponentByClass<UIkkiXpReceiverComponent>() : nullptr;
	if (Component && Amount > 0 && Receiver->HasAuthority())
	{
		Component->ClientReceiveXp(Amount);
	}
}

void UIkkiXpReceiverComponent::ClientReceiveXp_Implementation(int32 Amount)
{
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UIkkiProgression* Progression = GameInstance ? GameInstance->GetSubsystem<UIkkiProgression>() : nullptr;
	if (!Progression)
	{
		return;
	}
	const int32 Gained = Progression->AddXp(Amount);
	bLevelUp = Gained > 0;
	Message = bLevelUp
		? FString::Printf(TEXT("Pilote %s !"), *IkkiLevelText::Make(Progression->GetLevel()))
		: FString::Printf(TEXT("+%d XP"), Amount);
	MessageTime = GetWorld()->GetTimeSeconds();
}

FString UIkkiXpReceiverComponent::GetRecentMessage() const
{
	const double Duration = bLevelUp ? LevelUpMessageDuration : XpMessageDuration;
	return GetWorld() && GetWorld()->GetTimeSeconds() - MessageTime < Duration ? Message : FString();
}
