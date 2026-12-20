#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiTestArena.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

/**
 * Terrain d'essai provisoire : un grand sol, une forêt de piliers pour sentir la vitesse,
 * et un éclairage de base si le niveau n'en a pas. Créé automatiquement par le Game Mode.
 */
UCLASS()
class PROJECTIKKI_API AIkkiTestArena : public AActor
{
	GENERATED_BODY()

public:
	AIkkiTestArena();

	/** Demi-côté de la zone jouable (le sol), en cm. */
	float GetHalfSize() const { return GroundSize * 0.5f; }

	/** Retire les piliers dont le pied est à moins de Radius (à plat) de Location (anneaux de course). */
	void RemovePillarsNear(const FVector& Location, float Radius);

protected:
	virtual void BeginPlay() override;

private:
	void BuildPillars();
	void EnsureLighting();
	void SpawnTrainingTargets();

	/** Côté du sol, en cm (20 km). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float GroundSize = 2000000.f;

	/** Espacement des piliers, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PillarSpacing = 25000.f;

	/** Demi-largeur de la zone couverte de piliers, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PillarAreaHalfSize = 800000.f;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Ground;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UInstancedStaticMeshComponent> Pillars;
};
