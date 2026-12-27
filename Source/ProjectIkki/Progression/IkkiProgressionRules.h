#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiProgressionRules.generated.h"

/**
 * Règles de progression, lues dans Data/ :
 * - Niveaux.csv (Niveau;XP;Points) : XP pour passer au niveau suivant (vide au dernier), points à placer gagnés
 *   en atteignant ce niveau. Le niveau maximum est la dernière ligne.
 * - Stats.csv (Id;Nom;ParPoint;Unite;Note) : ce que donne un point placé dans une stat, avant le coefficient
 *   de l'avion (Fiches.csv, UIkkiShipSheets).
 * - Reprise.csv (De;A;Objet;Quantite) : prix pour reprendre un point, par palier de points déjà repris
 *   (A vide = sans fin) ; Objet = CREDITS ou l'id d'un objet du jeu.
 * Un seul niveau : celui du pilote, quel que soit l'avion.
 */
UCLASS()
class PROJECTIKKI_API UIkkiProgressionRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetMaxLevel() const { return Levels.Num(); }

	/** Expérience pour passer du niveau Level au suivant (0 au niveau maximum). */
	int32 GetXpToNext(int32 Level) const;

	/** Points à placer gagnés en tout au niveau Level. */
	int32 GetPointsAtLevel(int32 Level) const;

	const FIkkiStatDefinition& GetStat(EIkkiStat Stat) const { return Stats[static_cast<int32>(Stat)]; }

	/** Prix du prochain point repris, quand on en a déjà repris RefundedSoFar. */
	FIkkiRefundCost GetRefundCost(int32 RefundedSoFar) const;

private:
	void ReadLevels();
	void ReadStats();
	void ReadRefunds();

	struct FRefundTier
	{
		int32 First = 1;
		int32 Last = MAX_int32;
		FIkkiRefundCost Cost;
	};
	TArray<FRefundTier> RefundTiers;

	struct FLevelRow
	{
		int32 XpToNext = 0;
		int32 Points = 0;
	};

	/** Index = niveau - 1. */
	TArray<FLevelRow> Levels;

	FIkkiStatDefinition Stats[IkkiStatCount];
};
