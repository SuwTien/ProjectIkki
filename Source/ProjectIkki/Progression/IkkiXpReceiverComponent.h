#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiXpReceiverComponent.generated.h"

/**
 * Sur l'avion : reçoit l'expérience des mobs abattus et la donne à la classe pilotée
 * (progression gardée sur le PC du joueur). Le serveur décide qui a abattu le mob.
 * Garde le dernier message (« +12 XP », « Niveau 5 ! ») pour le HUD.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiXpReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiXpReceiverComponent();

	/** Serveur : donne de l'expérience au joueur qui pilote cet avion (sans effet si l'acteur n'en a pas). */
	static void GiveXp(AActor* Receiver, int32 Amount);

	/** Serveur vers le joueur qui a abattu le mob. */
	UFUNCTION(Client, Reliable)
	void ClientReceiveXp(int32 Amount);

	/** Dernière expérience gagnée, pendant quelques secondes ; vide sinon. */
	FString GetRecentMessage() const;

	/** Vrai juste après un niveau gagné (message en grand). */
	bool IsLevelUpMessage() const { return bLevelUp && !GetRecentMessage().IsEmpty(); }

private:
	FString Message;
	double MessageTime = -100.0;
	bool bLevelUp = false;
};
