#pragma once

#include "CoreMinimal.h"
#include "IkkiMobSettings.generated.h"

/** Façon de bouger d'un mob (colonne Type de Mobs.csv : VOLANT ou SOL). */
UENUM(BlueprintType)
enum class EIkkiMobMovement : uint8
{
	Flying,
	Ground
};

/** Fiche d'un type de mob, lue dans Data/Mobs.csv (UIkkiMobCatalog). Unités : cm, s. */
USTRUCT(BlueprintType)
struct PROJECTIKKI_API FIkkiMobSettings
{
	GENERATED_BODY()

	/** Identifiant de la fiche (colonne Id de Mobs.csv). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	FName Id;

	/** Nom affiché. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	FString Name;

	/** Volant ou au sol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	EIkkiMobMovement Movement = EIkkiMobMovement::Flying;

	/** Taille : 1 = mob moyen, 2 = deux fois plus grand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float Scale = 1.f;

	/** Vitesse de balade, en cm/s (l'avion vole à 5000 en vitesse normale). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float Speed = 2500.f;

	/** Distance maximale d'un point de balade au suivant, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float WanderDistance = 60000.f;

	/** Hauteur minimale au-dessus du relief le long du chemin, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float MinClearance = 8000.f;

	/** Hauteur supplémentaire tirée au hasard au-dessus du minimum, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float ExtraHeight = 25000.f;

	/** Distance minimale entre un point de balade et le bord de la zone, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float EdgeMargin = 30000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float MaxHealth = 150.f;

	/** Temps avant de réapparaître après avoir été abattu, en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float RespawnDelay = 20.f;

	/** Table de butin (Data/Butin.csv, colonne Source) de ces mobs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	FName LootSource = TEXT("MOB_VOLANT");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	FLinearColor Color = FLinearColor(0.55f, 0.1f, 0.85f);
};
