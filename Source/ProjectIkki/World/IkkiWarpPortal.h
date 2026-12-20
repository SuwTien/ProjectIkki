#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiWarpPortal.generated.h"

class UStaticMeshComponent;

/**
 * Portail de warp : un grand cercle. L'avion du joueur qui le traverse part vers une autre zone
 * (ou en ville). Le voyage lui-même est fait par UIkkiWarpComponent, sur le contrôleur du joueur.
 */
UCLASS()
class PROJECTIKKI_API AIkkiWarpPortal : public AActor
{
	GENERATED_BODY()

public:
	AIkkiWarpPortal();

	/** Zone d'arrivée (index de IkkiZones), ou IkkiZones::Town pour la ville. */
	void SetDestination(int32 InDestination);
	int32 GetDestination() const { return Destination; }

	/** Rayon intérieur du portail, en cm. */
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
