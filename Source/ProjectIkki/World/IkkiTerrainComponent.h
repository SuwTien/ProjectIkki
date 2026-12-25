#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Data/IkkiTerrainSettings.h"
#include "IkkiTerrainComponent.generated.h"

/**
 * Sol avec relief (collines, vallées, plaines) construit par le code à partir d'un bruit.
 * Toujours identique pour les mêmes réglages. Bloque tout (avions, missiles, rayons).
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiTerrainComponent : public UProceduralMeshComponent
{
	GENERATED_BODY()

public:
	UIkkiTerrainComponent(const FObjectInitializer& ObjectInitializer);

	/** Construit le maillage et sa collision (en une fois, avant de poser le reste). */
	void BuildTerrain();

	/** Hauteur du sol à cette position (coordonnées locales au terrain), en cm. */
	float GetHeightAt(float X, float Y) const;

	/** Plus haut point du sol dans un disque (centre + deux cercles de points), en cm. */
	float GetMaxHeightAround(float X, float Y, float Radius) const;

	float GetHalfSize() const { return Settings.Size * 0.5f; }

	/**
	 * Empreinte du maillage, pour le cache de collisions de l'éditeur (DDC). Sans elle, tous les terrains ont la même clé
	 * et Unreal ressert la collision d'un ancien relief. Calculée sur le contenu : elle change avec les réglages,
	 * avec la formule de GetHeightAt, et à chaque section ajoutée.
	 */
	virtual void GetMeshId(FString& OutMeshId) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiTerrainSettings Settings;

private:
	FVector GetNormalAt(float X, float Y, float Step) const;
};
