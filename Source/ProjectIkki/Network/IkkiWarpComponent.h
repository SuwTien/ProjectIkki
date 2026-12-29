#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiWarpComponent.generated.h"

/**
 * Voyage d'une zone à l'autre (portails), sur le contrôleur du joueur.
 * Seul : recharge le terrain de la nouvelle zone. En ligne : le groupe vote (UIkkiWarpVoteComponent, serveur),
 * puis le serveur emmène tout le monde, en ville aussi. Accueil : choix du personnage, chacun pour soi.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiWarpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiWarpComponent();

	/** Zone d'arrivée (index de IkkiZones) IkkiZones::Town ou IkkiZones::Menu. */
	void RequestWarp(int32 Destination);

	/** Zone chargée dans ce monde, ou IkkiZones::Town, ou IkkiZones::NoZone. */
	static int32 GetCurrentZone(const UWorld* World);

	/** Adresse d'une zone ou de la ville, avec la zone quittée (pour arriver devant le portail du retour) ; Mode = solo ou listen. */
	static FString MakeZoneUrl(const UWorld* World, const TCHAR* Mode, int32 Destination);

	/** Le groupe part (appelé chez chaque joueur) : écran de chargement, si l'adresse mène à une zone. */
	void NotifyGroupTravel(const FString& Url);

	/** Message sur le vote en cours ou son résultat, pour le HUD (vide sinon). */
	FString GetRecentMessage() const;

	/** Serveur -> joueur : un autre joueur a passé un portail, accepte-t-on de le suivre ? */
	UFUNCTION(Client, Reliable)
	void ClientAskWarp(const FString& RequesterName, int32 Destination);

	/** Serveur -> joueur : le vote est fini (la question se ferme), avec la raison à afficher. */
	UFUNCTION(Client, Reliable)
	void ClientEndVote(const FString& Reason, float Duration);

	UFUNCTION(Client, Reliable)
	void ClientShowMessage(const FString& Text, float Duration);

	/** Message au joueur qui pilote cet avion ou ce personnage ; sans effet s'il n'y en a pas. */
	static void ShowMessageTo(const APawn* Pawn, const FString& Text, float Duration);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION(Server, Reliable)
	void ServerRequestWarp(int32 Destination);

	UFUNCTION(Server, Reliable)
	void ServerAnswerWarp(bool bAccepted);

	void ShowLoading(int32 Destination);
	/** L'écran de chargement survit au changement de map : on le retire à l'arrivée. */
	void HideLoading();
	void TravelNow();

	FString PendingUrl;
	FTimerHandle TravelTimer;

	FString Message;
	double MessageEndTime = 0.0;
};
