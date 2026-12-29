#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiSea.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * Mer d'un niveau : un grand plan avec un matériau animé (léger, pas le plugin Water), à la hauteur de l'acteur.
 * Dure comme le sol : l'avion rebondit dessus et le rase-mottes y marche. Personne ne s'y pose (IkkiGroundQuery).
 * Posée dans le niveau, donc sans réseau.
 */
UCLASS()
class PROJECTIKKI_API AIkkiSea : public AActor
{
	GENERATED_BODY()

public:
	AIkkiSea();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Côté du plan d'eau, en cm : bien plus grand que la zone, pour que la mer aille jusqu'à l'horizon. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float Size = 20000000.f;

private:
	void ApplySize();

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Surface;

	/** La partie solide, juste sous la surface. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UBoxComponent> Solid;
};
