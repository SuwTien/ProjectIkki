#pragma once

#include "CoreMinimal.h"
#include "IkkiZoneSettings.generated.h"

/** Une zone (carte) du jeu, lue dans Data/Zones.csv : son nom, son relief, ses couleurs et sa lumière. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiZoneSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FString Name;

	/** Côté de la zone, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float Size = 2000000.f;

	/** Niveau Unreal de la zone (« /Game/Maps/... »), modifiable dans l'éditeur ; vide = relief fabriqué par le code. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FString LevelPath;

	/** Place dans la liste du warp shop (petit = en haut). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	int32 Order = 0;

	bool HasLevel() const { return !LevelPath.IsEmpty(); }

	/** Graine du relief : un autre nombre donne d'autres montagnes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	int32 Seed = 7;

	/** Hauteur des plus hauts sommets, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float MaxHeight = 200000.f;

	/** Taille des grandes collines, en cm (les moyennes et petites en découlent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float HillSize = 600000.f;

	/** Part de plaines plates (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float FlatAmount = 0.15f;

	/** Nombre de marches du relief (plateaux) ; 0 = collines douces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	int32 Terraces = 0;

	/** Part de chaque marche occupée par la falaise (0 à 1) : petit = falaises raides. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float CliffWidth = 0.3f;

	/** Couleurs du sol : bas, pentes, sommets ; les limites sont des parts de la hauteur max (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FLinearColor LowColor = FLinearColor(0.18f, 0.32f, 0.16f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FLinearColor SlopeColor = FLinearColor(0.18f, 0.32f, 0.16f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FLinearColor HighColor = FLinearColor(0.18f, 0.32f, 0.16f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float SlopeLevel = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float HighLevel = 0.75f;

	/** Soleil : hauteur au-dessus de l'horizon et direction, en degrés ; couleur et force (lux). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float SunHeight = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float SunDirection = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FLinearColor SunColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float SunIntensity = 10.f;

	/** Brume : épaisseur (0 = aucune) et couleur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	float FogDensity = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FLinearColor FogColor = FLinearColor(0.6f, 0.7f, 0.85f);

	/** Affichée dans la liste du warp shop, en ville. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	bool bReachableFromTown = false;

	/** Ouverte à tous dès le départ ; sinon chaque personnage doit la débloquer (UIkkiZoneUnlocks). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	bool bOpenFromStart = false;
};

/** Un pad d'atterrissage d'une zone (Data/Pads.csv). */
struct FIkkiPadSpot
{
	/** Position au sol, en cm, depuis le centre de la zone. */
	FVector2D Position = FVector2D::ZeroVector;
	/** Cap de sa longueur, en degrés. */
	float Yaw = 0.f;
};

/** Un portail d'une zone (Data/Portails.csv) : sa place et où il mène. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiPortalSpot
{
	GENERATED_BODY()

	/** Position au sol, en cm, depuis le centre de la zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FVector2D Position = FVector2D::ZeroVector;

	/** Zone d'arrivée (index), IkkiZones::Town ou IkkiZones::Menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	int32 Destination = 0;

	/** Orientation du portail : il regarde vers le centre (au centre même : vers le départ, qui regarde vers +X). */
	FRotator GetFacing() const
	{
		return Position.IsNearlyZero() ? FRotator(0.f, 180.f, 0.f)
			: FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(-Position.Y, -Position.X)), 0.f);
	}
};
