#pragma once

#include "CoreMinimal.h"
#include "IkkiTownSettings.generated.h"

/** Plan de la ville : une place carrée au centre et quatre rues bordées de murs. Unités : cm. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiTownSettings
{
	GENERATED_BODY()

	/** Demi-côté de la place centrale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float PlazaHalfSize = 4000.f;

	/** Demi-largeur des rues. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float StreetHalfWidth = 900.f;

	/** Longueur des rues, depuis le bord de la place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float StreetLength = 5000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float WallHeight = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float WallThickness = 200.f;

	/** Largeur minimale d'un emplacement de boutique le long des murs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float ShopWidth = 1200.f;

	/** Part de l'emplacement ouverte dans le mur par une boutique encastrée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float ShopOpening = 0.55f;

	/** Côté des dalles du sol (elles font sentir qu'on avance). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float TileSize = 1000.f;

	/** Rayon des portails de la ville, à la taille du personnage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float PortalRadius = 350.f;

	/** Écart entre deux joueurs à l'arrivée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float SpawnSpacing = 200.f;

	/** Les joueurs arrivent à cette distance du centre, face à la rue de l'avant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ville")
	float SpawnDistance = 1500.f;
};
