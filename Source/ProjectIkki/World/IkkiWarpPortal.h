#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiWarpPortal.generated.h"

class UStaticMeshComponent;

/**
 * Portail de warp : un grand cercle. L'avion ou le personnage du joueur qui le traverse part vers une autre zone
 * (ou en ville). Le voyage lui-même est fait par UIkkiWarpComponent, sur le contrôleur du joueur.
 */
UCLASS()
class PROJECTIKKI_API AIkkiWarpPortal : public AActor
{
	GENERATED_BODY()

public:
	AIkkiWarpPortal();

	/** Zone d'arrivée (index de IkkiZones), IkkiZones::Town (ville) ou IkkiZones::Menu (accueil). */
	void SetDestination(int32 InDestination);
	int32 GetDestination() const { return Destination; }

	/** Rayon réel, avec l'échelle du portail (plus petit en ville), en cm. */
	float GetScaledRadius() const { return Radius * GetActorScale3D().X; }

	/** Rayon intérieur du portail à l'échelle 1 (zones de vol), en cm. */
	static constexpr float Radius = 6000.f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Segments;

	int32 Destination = 0;
	FVector LastPawnLocation = FVector::ZeroVector;
	bool bHasLastLocation = false;
	bool bTriggered = false;
};
