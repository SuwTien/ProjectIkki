#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiFormationComponent.generated.h"

class AIkkiPlayerState;
struct FIkkiFormation;

/**
 * Demandes de formation d'un joueur, sur son contrôleur : la fenêtre Formation (F) appelle les fonctions Server…,
 * le serveur vérifie (IkkiFormations), puis prévient les joueurs par le message du HUD (UIkkiWarpComponent).
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiFormationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiFormationComponent();

	/** Mot de passe vide : tout le monde peut entrer. */
	UFUNCTION(Server, Reliable)
	void ServerCreate(const FString& Password);

	UFUNCTION(Server, Reliable)
	void ServerJoin(int32 FormationId, const FString& Password);

	UFUNCTION(Server, Reliable)
	void ServerLeave();

	/** Chef seulement ; sans formation, en crée une (sans mot de passe). L'autre joueur reçoit une question. */
	UFUNCTION(Server, Reliable)
	void ServerInvite(AIkkiPlayerState* Player);

	UFUNCTION(Server, Reliable)
	void ServerKick(AIkkiPlayerState* Member);

	UFUNCTION(Server, Reliable)
	void ServerMakeLeader(AIkkiPlayerState* Member);

	/** Serveur : ce joueur quitte la partie. */
	void NotifyPlayerLeft();

	/** Joueur de ce contrôleur. */
	AIkkiPlayerState* GetPlayer() const;

private:
	UFUNCTION(Client, Reliable)
	void ClientAskJoin(const FString& InviterName);

	UFUNCTION(Server, Reliable)
	void ServerAnswerInvite(bool bAccepted);

	bool HasPendingInvite() const;
	/** Vrai si ce joueur est le chef de Member (et pas lui-même). */
	bool CanCommand(const AIkkiPlayerState* Member) const;
	void LeaveAndTell(AIkkiPlayerState& Player, const TCHAR* Reason);

	/** Message sur l'écran d'un joueur (serveur). */
	static void Tell(const AIkkiPlayerState* Player, const FString& Text);
	static void TellAll(const FIkkiFormation& Formation, const FString& Text);

	/** Temps pour répondre à une invitation, en s. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float InviteDuration = 30.f;

	/** Invitation reçue, en attente de réponse (serveur). */
	int32 InviteFormationId = 0;
	double InviteDeadline = 0.0;
	TWeakObjectPtr<AIkkiPlayerState> Inviter;
};
