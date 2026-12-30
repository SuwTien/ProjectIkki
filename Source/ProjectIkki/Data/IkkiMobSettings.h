#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiMobAttack.h"
#include "IkkiMobSettings.generated.h"

/** Façon de bouger d'un mob (colonne Type de Mobs.csv : VOLANT ou SOL). */
UENUM(BlueprintType)
enum class EIkkiMobMovement : uint8
{
	Flying,
	Ground
};

/** Humeur d'un mob (colonne Comportement de Mobs.csv). */
UENUM(BlueprintType)
enum class EIkkiMobTemper : uint8
{
	/** PACIFIQUE : ne tire jamais. */
	Peaceful,
	/** RIPOSTE : tire sur qui l'a touché. */
	Retaliate,
	/** AGRESSIF : tire sur le joueur le plus proche à portée. */
	Aggressive,
	/** FUYARD : ne tire pas ; touché, il s'enfuit vite loin du tireur. */
	Flee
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

	/** Modèle 3D d'un mob volant : Id d'une ligne de Data/Avions.csv (colonne Modele de Mobs.csv ; vide = silhouette en blocs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	FName Hull;

	/** Volant ou au sol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	EIkkiMobMovement Movement = EIkkiMobMovement::Flying;

	/** Pacifique, riposte ou agressif. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	EIkkiMobTemper Temper = EIkkiMobTemper::Peaceful;

	/** Entraide : touché, tout son groupe prend le tireur pour cible (ou fuit, pour des fuyards). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	bool bPackHelp = false;

	/** Expérience donnée à celui qui l'abat (colonne XP ; vide = Vie / 10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	int32 Xp = 0;

	/** Niveau affiché à côté du nom (colonne Niveau ; 0 ou vide = pas de niveau). Plus haut que celui du pilote, il protège le mob (Data/EcartNiveau.csv). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	int32 Level = 0;

	/** Dégâts en moins, en % (colonne Defense ; vide = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float Defense = 0.f;

	/** Se retire de la précision du tireur, en % (colonne Evasion ; vide = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	float Evasion = 0.f;

	/** Attaque (ligne de Data/Attaques.csv), recopiée ici à la lecture des fiches. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mob")
	FIkkiMobAttack Attack;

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
