#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiWarpComponent.generated.h"

/**
 * Voyage d'une zone à l'autre (portails), sur le contrôleur du joueur.
 * Seul : recharge le terrain de la nouvelle zone. En ligne : le serveur emmène tout le groupe
 * (un seul hôte pour l'instant). Ville : retour au menu (la vraie ville viendra plus tard).
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiWarpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiWarpComponent();

	/** Zone d'arrivée (index de IkkiZones) ou IkkiZones::Town. */
	void RequestWarp(int32 Destination);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION(Server, Reliable)
	void ServerRequestWarp(int32 Destination);

	void ShowLoading(const FText& Text);
	/** L'écran de chargement survit au changement de map : on le retire à l'arrivée. */
	void HideLoading();
	void TravelNow();
	/** Zone où l'on est (pour arriver devant le portail du retour), ou IkkiZones::NoZone. */
	int32 GetCurrentZone() const;

	FString PendingUrl;
	bool bPendingServerTravel = false;
	FTimerHandle TravelTimer;
};
