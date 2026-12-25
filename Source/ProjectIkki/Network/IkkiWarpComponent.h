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

	/** Zone chargée dans ce monde, ou IkkiZones::Town, ou IkkiZones::NoZone. */
	static int32 GetCurrentZone(const UWorld* World);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION(Server, Reliable)
	void ServerRequestWarp(int32 Destination);

	void ShowLoading(const FText& Text);
	/** L'écran de chargement survit au changement de map : on le retire à l'arrivée. */
	void HideLoading();
	void TravelNow();
	/** Adresse d'une zone ou de la ville, avec la zone quittée (pour arriver devant le portail du retour) ; Mode = solo ou listen. */
	FString MakeZoneUrl(const TCHAR* Mode, int32 Destination) const;

	FString PendingUrl;
	bool bPendingServerTravel = false;
	FTimerHandle TravelTimer;
};
