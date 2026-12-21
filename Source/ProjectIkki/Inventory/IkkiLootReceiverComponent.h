#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiLootReceiverComponent.generated.h"

/**
 * Sur l'avion : reçoit le contenu des caisses ramassées et le range dans l'inventaire du joueur
 * (qui est gardé sur son PC). En ligne, le serveur décide qui ramasse et prévient ce joueur.
 * Garde le dernier message (« +52 crédits ») pour le HUD.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiLootReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiLootReceiverComponent();

	/** Serveur (ou machine qui possède la caisse) vers le joueur qui a ramassé. */
	UFUNCTION(Client, Reliable)
	void ClientReceiveLoot(int32 Credits, const TArray<FName>& Items);

	/** Dernier butin ramassé, pendant quelques secondes ; vide sinon. */
	FString GetRecentMessage() const;

private:
	FString Message;
	double MessageTime = -100.0;
};
