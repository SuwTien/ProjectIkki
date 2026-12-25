#include "Network/IkkiWarpVoteComponent.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Network/IkkiWarpComponent.h"
#include "TimerManager.h"
#include "World/IkkiZoneCatalog.h"

namespace
{
	constexpr float WarpVoteCheckInterval = 0.5f;

	FString GetWarpVoterName(const APlayerController& Player)
	{
		return Player.PlayerState ? Player.PlayerState->GetPlayerName() : FString(TEXT("Un joueur"));
	}

	/** Appelle Action sur le composant de voyage de chaque joueur de la partie. */
	void ForEachWarpPlayer(const UWorld& World, TFunctionRef<void(APlayerController&, UIkkiWarpComponent&)> Action)
	{
		for (FConstPlayerControllerIterator It = World.GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Player = It->Get();
			if (UIkkiWarpComponent* Warp = Player ? Player->FindComponentByClass<UIkkiWarpComponent>() : nullptr)
			{
				Action(*Player, *Warp);
			}
		}
	}
}

void UIkkiWarpVoteComponent::Request(APlayerController& Requester, int32 InDestination)
{
	UIkkiWarpComponent* RequesterWarp = Requester.FindComponentByClass<UIkkiWarpComponent>();
	if (!RequesterWarp || GetWorld()->IsInSeamlessTravel())
	{
		return;
	}
	if (bVoting)
	{
		// Passer le même portail que le demandeur vaut aussi un oui.
		if (InDestination == Destination && Waiting.Contains(&Requester))
		{
			RequesterWarp->ClientEndVote(FString(), 0.f);
			Answer(Requester, true);
		}
		return;
	}

	Destination = InDestination;
	Waiting.Reset();
	const FString Place = IkkiZones::GetDestinationName(Destination);
	ForEachWarpPlayer(*GetWorld(), [&](APlayerController& Player, UIkkiWarpComponent& Warp)
	{
		// Un joueur encore en chargement ne peut pas répondre : il suivra le groupe.
		if (&Player != &Requester && Player.HasClientLoadedCurrentWorld())
		{
			Waiting.Add(&Player);
			Warp.ClientAskWarp(GetWarpVoterName(Requester), Destination);
		}
	});
	if (Waiting.IsEmpty())
	{
		Travel();
		return;
	}

	bVoting = true;
	Deadline = GetWorld()->GetTimeSeconds() + VoteDuration;
	RequesterWarp->ClientShowMessage(FString::Printf(TEXT("%s : en attente de l'accord du groupe..."), *Place), VoteDuration);
	GetWorld()->GetTimerManager().SetTimer(CheckTimer, this, &UIkkiWarpVoteComponent::Check, WarpVoteCheckInterval, true);
}

void UIkkiWarpVoteComponent::Answer(APlayerController& Player, bool bAccepted)
{
	if (!bVoting || !Waiting.Contains(&Player))
	{
		return;
	}
	if (!bAccepted)
	{
		Stop(FString::Printf(TEXT("%s a refus\u00E9 le voyage."), *GetWarpVoterName(Player)));
		return;
	}
	Waiting.Remove(&Player);
	Check();
}

void UIkkiWarpVoteComponent::Check()
{
	Waiting.RemoveAll([](const TWeakObjectPtr<APlayerController>& Player) { return !Player.IsValid(); });
	if (Waiting.IsEmpty())
	{
		Travel();
	}
	else if (GetWorld()->GetTimeSeconds() >= Deadline)
	{
		Stop(TEXT("Voyage annul\u00E9 : tout le monde n'a pas r\u00E9pondu."));
	}
}

void UIkkiWarpVoteComponent::Stop(const FString& Reason)
{
	bVoting = false;
	Waiting.Reset();
	GetWorld()->GetTimerManager().ClearTimer(CheckTimer);
	ForEachWarpPlayer(*GetWorld(), [&](APlayerController&, UIkkiWarpComponent& Warp)
	{
		Warp.ClientEndVote(Reason, ResultDuration);
	});
}

void UIkkiWarpVoteComponent::Travel()
{
	bVoting = false;
	GetWorld()->GetTimerManager().ClearTimer(CheckTimer);
	GetWorld()->ServerTravel(UIkkiWarpComponent::MakeZoneUrl(GetWorld(), TEXT("listen"), Destination));
}
