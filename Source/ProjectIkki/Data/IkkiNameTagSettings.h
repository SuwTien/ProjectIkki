#pragma once

#include "CoreMinimal.h"
#include "IkkiNameTagSettings.generated.h"

/** Qui porte l'étiquette : chaque genre a sa ligne dans Data/Etiquettes.csv. */
UENUM(BlueprintType)
enum class EIkkiNameTagKind : uint8
{
	/** VILLE : personnage d'un joueur, à pied. */
	TownPlayer,
	/** VOL : avion d'un joueur. */
	FlyingPlayer,
	/** MOB. */
	Mob
};

/**
 * Taille du nom affiché au-dessus d'un joueur ou d'un mob : il rétrécit de NearSize à FarSize entre NearDistance
 * et FarDistance, garde FarSize ensuite, et s'efface à l'approche de MaxDistance. Distances en cm.
 */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiNameTagSettings
{
	GENERATED_BODY()

	/** Taille des lettres de près, pour un écran de 1080 lignes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etiquette")
	float NearSize = 16.f;

	/** Plus petite taille, encore lisible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etiquette")
	float FarSize = 11.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etiquette")
	float NearDistance = 15000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etiquette")
	float FarDistance = 100000.f;

	/** Au-delà, plus de nom (sauf la cible verrouillée et les membres de sa formation). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etiquette")
	float MaxDistance = 400000.f;

	/** Hauteur au-dessus du centre, pour une taille normale (un mob deux fois plus grand : deux fois plus haut). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Etiquette")
	float Height = 450.f;
};
