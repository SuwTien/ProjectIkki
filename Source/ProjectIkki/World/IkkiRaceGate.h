#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiRaceGate.generated.h"

class UStaticMeshComponent;

/**
 * Anneau de course : un cercle de blocs, sans collision, dont l'axe est l'avant de l'acteur.
 * Ne gère pas la course : AIkkiRaceCourse dit s'il est le prochain (vert) ou non (gris)
 * et teste les passages avec HasBeenCrossed.
 */
UCLASS()
class PROJECTIKKI_API AIkkiRaceGate : public AActor
{
	GENERATED_BODY()

public:
	AIkkiRaceGate();

	void SetHighlighted(bool bHighlighted);

	/** Vrai si le segment From → To traverse le disque de l'anneau. */
	bool HasBeenCrossed(const FVector& From, const FVector& To) const;

	/** Rayon intérieur de l'anneau, en cm. */
	static constexpr float Radius = 2500.f;

private:
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Segments;
};
