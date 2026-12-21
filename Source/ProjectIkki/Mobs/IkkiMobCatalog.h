#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiMobSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiMobCatalog.generated.h"

/** Une ligne du peuplement : combien de mobs de cette fiche dans la zone. */
struct FIkkiMobGroup
{
	const FIkkiMobSettings* Mob = nullptr;
	int32 Count = 0;
};

/**
 * Fiches de mobs, lues au démarrage dans Data (éditable dans Excel) :
 * - Mobs.csv : Id;Nom;Type;Vie;Vitesse;Balade;HauteurMin;HauteurExtra;Reapparition;Couleur;Taille;Butin
 *   ;Comportement;Attaque (Type = VOLANT ou SOL, vitesse en m/s, distances en m, réapparition en s,
 *   Butin = colonne Source de Butin.csv, Comportement = PACIFIQUE, RIPOSTE ou AGRESSIF, Attaque = Id d'Attaques.csv) ;
 * - Attaques.csv : Id;Type;Degats;Portee;Cadence;VitesseTir (Type = brique programmée : BOULE ; portée en m,
 *   cadence = secondes entre deux tirs, vitesse du tir en m/s) ;
 * - Peuplement.csv : Zone;Mob;Nombre (Zone = numéro de la zone, 1 = la première).
 * Plus tard la même fiche portera les compétences.
 */
UCLASS()
class PROJECTIKKI_API UIkkiMobCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FIkkiMobSettings* Find(FName Id) const { return Mobs.Find(Id); }

	/** Mobs à faire apparaître dans la zone (index 0 = zone 1). Sans peuplement lu : 200 mobs de la fiche par défaut. */
	TArray<FIkkiMobGroup> GetPopulation(int32 ZoneIndex) const;

private:
	void ReadAttacks();
	void ReadMobs();
	void ReadPopulation();

	struct FPopulationLine
	{
		int32 ZoneIndex = 0;
		FName Mob;
		int32 Count = 0;
	};

	TMap<FName, FIkkiMobAttack> Attacks;
	TMap<FName, FIkkiMobSettings> Mobs;
	TArray<FPopulationLine> Population;
	/** Fiche de secours si Mobs.csv manque (valeurs du code). */
	FIkkiMobSettings DefaultMob;
};
