#pragma once

#include "CoreMinimal.h"
#include "IkkiTerrainSettings.generated.h"

/**
 * Réglages du relief généré par le code. Mêmes réglages = même terrain, partout et à chaque partie
 * (indispensable en ligne : chaque machine construit le même sol sans rien échanger). Unités : cm.
 */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiTerrainSettings
{
	GENERATED_BODY()

	/** Côté du terrain, en cm (20 km). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float Size = 2000000.f;

	/** Nombre de points par côté de la grille (plus = plus fin, plus lourd). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain", meta = (ClampMin = "3", ClampMax = "513"))
	int32 Resolution = 257;

	/** Hauteur des plus hauts sommets, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float MaxHeight = 200000.f;

	/** Taille des grandes collines, moyennes et petites bosses, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float LargeScale = 600000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float MediumScale = 250000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float SmallScale = 80000.f;

	/** Plus la valeur est haute, plus il y a de plaines plates (entre 0 et 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float FlatAmount = 0.15f;

	/** Rayon de la zone plate autour du départ, puis largeur de la transition, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float SpawnFlatRadius = 40000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float SpawnFlatBlend = 80000.f;

	/** Change ce nombre pour obtenir un autre terrain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	int32 Seed = 7;

	/** Couleur du sol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	FLinearColor GroundColor = FLinearColor(0.18f, 0.32f, 0.16f);
};
