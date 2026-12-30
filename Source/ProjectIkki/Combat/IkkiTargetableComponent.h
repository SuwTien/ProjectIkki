#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "IkkiTargetableComponent.generated.h"

/**
 * Marque un acteur comme cible possible (mob, avion d'un joueur).
 * Le HUD dessine un carré ou une flèche dessus ; la visée le cherche.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiTargetableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Vrai si cette cible nous vise (grosse flèche). */
	bool IsTargetingPlayer() const { return bTargetingPlayer; }

	/** Mis par le mob, sur chaque machine : vrai s'il vise l'avion de cette machine. */
	void SetTargetingPlayer(bool bInTargeting) { bTargetingPlayer = bInTargeting; }

	/** Couleur du petit point affiché de loin (celle du mob). */
	FLinearColor GetMarkerColor() const { return MarkerColor; }
	void SetMarkerColor(const FLinearColor& InColor) { MarkerColor = InColor; }

	/** Toujours repérable de loin, à toute distance (avions des joueurs) ; les mobs, eux, s'effacent au loin. */
	bool IsAlwaysVisible() const { return bAlwaysVisible; }
	void SetAlwaysVisible(bool bInAlwaysVisible) { bAlwaysVisible = bInAlwaysVisible; }

	FVector GetTargetLocation() const { return GetOwner()->GetActorLocation(); }

	/** Faux si la cible est détruite ou cachée (en attente de réapparition). */
	bool IsAvailable() const { return IsValid(GetOwner()) && !GetOwner()->IsHidden(); }

	/** Toutes les cibles du monde (peu nombreuses pour l'instant). */
	static void GetAllTargets(const UWorld* World, TArray<UIkkiTargetableComponent*>& OutTargets);

private:
	bool bTargetingPlayer = false;
	bool bAlwaysVisible = false;
	FLinearColor MarkerColor = FLinearColor(0.22f, 0.22f, 0.22f); // Gris : le même petit point pour tous les mobs (Ced).
};
