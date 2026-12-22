#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiWarpComponent.generated.h"

/**
 * Voyage d'une zone à l'autre (portails), sur le contrôleur du joueur.
 * Seul : recharge le terrain de la nouvelle zone. En ligne : le serveur emmène tout le groupe
 * (un seul hôte pour l'instant), en ville aussi. Accueil : choix du personnage, chacun pour soi.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiWarpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiWarpComponent();

	/** Zone d'arrivée (index de IkkiZones) IkkiZones::Town ou IkkiZones::Menu. */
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
	/** Zone où l'on est, ou IkkiZones::Town (pour arriver devant le portail du retour), ou IkkiZones::NoZone. */
	int32 GetCurrentZone() const;
	/** Adresse d'une zone ou de la ville ; Mode = solo ou listen. */
	FString MakeZoneUrl(const TCHAR* Mode, int32 Destination) const;

	FString PendingUrl;
	bool bPendingServerTravel = false;
	FTimerHandle TravelTimer;
};
