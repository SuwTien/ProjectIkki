#include "Network/IkkiOnlineSessions.h"

#include "Characters/IkkiPlaceMemory.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlinePresenceInterface.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "World/IkkiZoneCatalog.h"

namespace
{
	/** Marque nos parties : l'appli Steam de test (480) est partagée avec d'autres jeux. */
	const FName GameKey(TEXT("IKKI"));
	const FString GameValue(TEXT("1"));
	constexpr int32 MaxPlayers = 8;
	constexpr int32 LocalUser = 0;
}

void UIkkiOnlineSessions::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Invitation acceptée depuis Steam (« Rejoindre la partie » dans la liste d'amis Steam).
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		InviteHandle = Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(
			FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UIkkiOnlineSessions::OnInviteAccepted));
	}
}

void UIkkiOnlineSessions::Deinitialize()
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(InviteHandle);
	}
	Super::Deinitialize();
}

IOnlineSubsystem* UIkkiOnlineSessions::GetService() const
{
	// Au démarrage, le jeu n'a pas encore de monde : on prend alors le service par défaut.
	const UWorld* World = GetWorld();
	return World ? Online::GetSubsystem(World) : IOnlineSubsystem::Get();
}

IOnlineSessionPtr UIkkiOnlineSessions::GetSessions() const
{
	const IOnlineSubsystem* Service = GetService();
	return Service ? Service->GetSessionInterface() : nullptr;
}

FString UIkkiOnlineSessions::GetServiceName() const
{
	const IOnlineSubsystem* Service = GetService();
	return Service ? Service->GetSubsystemName().ToString() : FString(TEXT("aucun"));
}

void UIkkiOnlineSessions::HostGame()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions)
	{
		Status = FText::FromString(TEXT("Pas de service en ligne : partie locale seulement."));
		OpenHostedGame();
		return;
	}

	Status = FText::FromString(TEXT("Creation de la partie..."));
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		// Une ancienne partie traîne encore : on la ferme d'abord.
		DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(this, &UIkkiOnlineSessions::OnDestroyBeforeHost));
		Sessions->DestroySession(NAME_GameSession);
		return;
	}
	CreateSessionNow();
}

void UIkkiOnlineSessions::OnDestroyBeforeHost(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	}
	CreateSessionNow();
}

void UIkkiOnlineSessions::CreateSessionNow()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions)
	{
		return;
	}

	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = GetServiceName() == TEXT("NULL");
	Settings.NumPublicConnections = MaxPlayers;
	Settings.bShouldAdvertise = true;
	Settings.bUsesPresence = true;            // les amis voient la partie
	Settings.bAllowJoinViaPresence = true;    // et peuvent la rejoindre
	Settings.bAllowJoinInProgress = true;
	Settings.bUseLobbiesIfAvailable = true;
	Settings.Set(GameKey, GameValue, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &UIkkiOnlineSessions::OnCreateComplete));
	Sessions->CreateSession(LocalUser, NAME_GameSession, Settings);
}

void UIkkiOnlineSessions::OnCreateComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	}
	// Même si le service refuse, on héberge quand même (rejoignable par IP).
	Status = bWasSuccessful ? FText::GetEmpty() : FText::FromString(TEXT("Partie non publiee sur Steam (rejoignable par IP)."));
	OpenHostedGame();
}

void UIkkiOnlineSessions::OpenHostedGame()
{
	// L'hôte reprend là où son personnage a quitté ; ceux qui le rejoignent arrivent au départ de la même zone.
	const int32 Zone = GetGameInstance()->GetSubsystem<UIkkiPlaceMemory>()->PrepareResume();
	TravelTo(FString::Printf(TEXT("%s?listen?zone=%d"), *IkkiZones::GetLevelPath(Zone), Zone));
}

void UIkkiOnlineSessions::RefreshFriends(FIkkiOnFriendsUpdated OnUpdated)
{
	const IOnlineSubsystem* Service = GetService();
	IOnlineFriendsPtr FriendsInterface = Service ? Service->GetFriendsInterface() : nullptr;
	if (!FriendsInterface)
	{
		Friends.Reset();
		Status = FText::FromString(TEXT("Liste d'amis indisponible : Steam est-il lance ?"));
		OnUpdated.ExecuteIfBound();
		return;
	}

	Status = FText::FromString(TEXT("Lecture des amis..."));
	const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
	FriendsInterface->ReadFriendsList(LocalUser, ListName, FOnReadFriendsListComplete::CreateWeakLambda(this,
		[this, FriendsInterface, ListName, OnUpdated](int32, bool bWasSuccessful, const FString&, const FString& Error)
		{
			Friends.Reset();
			TArray<TSharedRef<FOnlineFriend>> Found;
			if (bWasSuccessful && FriendsInterface->GetFriendsList(LocalUser, ListName, Found))
			{
				for (const TSharedRef<FOnlineFriend>& Friend : Found)
				{
					const FOnlineUserPresence& Presence = Friend->GetPresence();
					if (!Presence.bIsOnline)
					{
						continue; // Seulement les amis connectés.
					}
					FIkkiFriendEntry& Entry = Friends.AddDefaulted_GetRef();
					Entry.Name = Friend->GetDisplayName();
					Entry.Id = Friend->GetUserId();
					Entry.bInGame = Presence.bIsPlayingThisGame;
				}
				// Ceux qui jouent en premier.
				Friends.StableSort([](const FIkkiFriendEntry& A, const FIkkiFriendEntry& B) { return A.bInGame && !B.bInGame; });
			}
			Status = bWasSuccessful
				? (Friends.Num() > 0 ? FText::GetEmpty() : FText::FromString(TEXT("Aucun ami connecte.")))
				: FText::FromString(FString::Printf(TEXT("Amis illisibles : %s"), *Error));
			OnUpdated.ExecuteIfBound();
		}));
}

void UIkkiOnlineSessions::JoinFriend(const FUniqueNetIdPtr& FriendId)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions || !FriendId.IsValid())
	{
		return;
	}
	Status = FText::FromString(TEXT("Recherche de la partie de l'ami..."));
	FindFriendHandle = Sessions->AddOnFindFriendSessionCompleteDelegate_Handle(LocalUser,
		FOnFindFriendSessionCompleteDelegate::CreateUObject(this, &UIkkiOnlineSessions::OnFindFriendComplete));
	Sessions->FindFriendSession(LocalUser, *FriendId);
}

void UIkkiOnlineSessions::OnFindFriendComplete(int32 LocalUserNum, bool bWasSuccessful, const TArray<FOnlineSessionSearchResult>& Results)
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnFindFriendSessionCompleteDelegate_Handle(LocalUserNum, FindFriendHandle);
	}

	for (const FOnlineSessionSearchResult& Result : Results)
	{
		FString Value;
		if (Result.IsValid() && Result.Session.SessionSettings.Get(GameKey, Value) && Value == GameValue)
		{
			JoinResult(Result);
			return;
		}
	}
	Status = FText::FromString(TEXT("Cet ami n'heberge pas de partie de Project Ikki."));
}

void UIkkiOnlineSessions::OnInviteAccepted(bool bWasSuccessful, int32 ControllerId, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& Invite)
{
	if (bWasSuccessful && Invite.IsValid())
	{
		JoinResult(Invite);
	}
}

void UIkkiOnlineSessions::JoinResult(const FOnlineSessionSearchResult& Result)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions)
	{
		return;
	}
	Status = FText::FromString(TEXT("Connexion..."));
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession); // On quitte l'ancienne partie avant d'en rejoindre une.
	}
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UIkkiOnlineSessions::OnJoinComplete));
	Sessions->JoinSession(LocalUser, NAME_GameSession, Result);
}

void UIkkiOnlineSessions::OnJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions)
	{
		return;
	}
	Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);

	FString Url;
	if (Result != EOnJoinSessionCompleteResult::Success || !Sessions->GetResolvedConnectString(SessionName, Url))
	{
		Status = FText::FromString(TEXT("Impossible de rejoindre cette partie."));
		return;
	}
	TravelTo(Url);
}

void UIkkiOnlineSessions::JoinAddress(const FString& Address)
{
	if (!Address.IsEmpty())
	{
		Status = FText::FromString(TEXT("Connexion..."));
		TravelTo(Address);
	}
}

void UIkkiOnlineSessions::TravelTo(const FString& Url)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (Url.StartsWith(TEXT("/"))) // Un niveau du jeu ; sinon, l'adresse d'un autre joueur.
	{
		UGameplayStatics::OpenLevel(World, FName(*Url.Left(Url.Find(TEXT("?")))), true, Url.Mid(Url.Find(TEXT("?")) + 1));
		return;
	}
	if (APlayerController* Controller = GetGameInstance()->GetFirstLocalPlayerController(World))
	{
		Controller->ClientTravel(Url, TRAVEL_Absolute);
	}
}
