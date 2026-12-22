#pragma once

#include "CoreMinimal.h"
#include "IkkiTerrainSettings.generated.h"

struct FIkkiZoneSettings;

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

	/** Marches du relief (plateaux et falaises) ; 0 = collines douces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	int32 Terraces = 0;

	/** Part de chaque marche occupée par la falaise (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float CliffWidth = 0.3f;

	/** Couleurs du sol par bande de hauteur : bas, pentes (au-dessus de SlopeLevel), sommets (au-dessus de HighLevel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	FLinearColor LowColor = FLinearColor(0.18f, 0.32f, 0.16f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	FLinearColor SlopeColor = FLinearColor(0.18f, 0.32f, 0.16f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	FLinearColor HighColor = FLinearColor(0.18f, 0.32f, 0.16f);

	/** Limites des bandes, en part de MaxHeight (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float SlopeLevel = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	float HighLevel = 0.75f;

	/** Recopie les réglages de relief et de couleur d'une zone (Data/Zones.csv). */
	void ApplyZone(const FIkkiZoneSettings& Zone);
};
