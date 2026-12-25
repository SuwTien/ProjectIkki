#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiWarpVoteComponent.generated.h"

class APlayerController;

/**
 * Vote du groupe avant un voyage, sur le Game Mode (donc serveur seulement) : un joueur passe un portail,
 * les autres répondent à une question, et tout le groupe part si tous acceptent. Un refus ou pas de réponse
 * à temps : personne ne part. Les messages passent par le UIkkiWarpComponent de chaque joueur.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiWarpVoteComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Passer le portail vaut un oui. Seul dans la partie : départ tout de suite. */
	void Request(APlayerController& Requester, int32 InDestination);

	void Answer(APlayerController& Player, bool bAccepted);

private:
	/** Part si tout le monde a dit oui (ceux qui ont quitté la partie ne comptent plus), arrête si le temps est écoulé. */
	void Check();
	void Stop(const FString& Reason);
	void Travel();

	/** Temps pour répondre, en s. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float VoteDuration = 20.f;

	/** Durée d'affichage du résultat, en s. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float ResultDuration = 5.f;

	/** Joueurs qui n'ont pas encore répondu. */
	TArray<TWeakObjectPtr<APlayerController>> Waiting;
	int32 Destination = 0;
	bool bVoting = false;
	double Deadline = 0.0;
	FTimerHandle CheckTimer;
};
