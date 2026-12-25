#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiOnlineSessions.generated.h"

/** Un ami Steam tel que l'affiche le menu « Rejoindre ». */
struct FIkkiFriendEntry
{
	FString Name;
	FUniqueNetIdPtr Id;
	bool bInGame = false;  // joue à ce jeu en ce moment
};

class IOnlineSubsystem;

DECLARE_DELEGATE(FIkkiOnFriendsUpdated);

/**
 * Parties en ligne par Steam (ou en réseau local sans Steam) : héberger, lister ses amis, rejoindre un ami.
 * Seul endroit qui parle au service en ligne. Vit tout le temps que le jeu est ouvert (entre les cartes).
 */
UCLASS()
class PROJECTIKKI_API UIkkiOnlineSessions : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Crée la partie (visible des amis), puis ouvre le terrain en hôte. */
	void HostGame();

	/** Relit la liste d'amis ; OnUpdated est appelé quand elle est prête. */
	void RefreshFriends(FIkkiOnFriendsUpdated OnUpdated);
	const TArray<FIkkiFriendEntry>& GetFriends() const { return Friends; }

	/** Cherche la partie de cet ami et la rejoint. */
	void JoinFriend(const FUniqueNetIdPtr& FriendId);

	/** Rejoindre par adresse IP (test sur un même PC ou en réseau local). */
	void JoinAddress(const FString& Address);

	/** Message à afficher dans le menu (état de la connexion, erreur). */
	FText GetStatus() const { return Status; }

	/** Nom du service utilisé ("STEAM", ou "NULL" si Steam n'est pas lancé). */
	FString GetServiceName() const;

private:
	IOnlineSubsystem* GetService() const;
	IOnlineSessionPtr GetSessions() const;
	void CreateSessionNow();
	/** Ouvre la partie hébergée, dans la zone où le personnage de l'hôte a quitté. */
	void OpenHostedGame();
	void TravelTo(const FString& Url);

	void OnDestroyBeforeHost(FName SessionName, bool bWasSuccessful);
	void OnCreateComplete(FName SessionName, bool bWasSuccessful);
	void OnFindFriendComplete(int32 LocalUserNum, bool bWasSuccessful, const TArray<FOnlineSessionSearchResult>& Results);
	void OnJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void OnInviteAccepted(bool bWasSuccessful, int32 ControllerId, FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& Invite);
	void JoinResult(const FOnlineSessionSearchResult& Result);

	TArray<FIkkiFriendEntry> Friends;
	FText Status;

	FDelegateHandle DestroyHandle;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindFriendHandle;
	FDelegateHandle JoinHandle;
	FDelegateHandle InviteHandle;
};
