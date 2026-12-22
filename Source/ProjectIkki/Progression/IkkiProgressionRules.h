#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiProgressionRules.generated.h"

/**
 * Règles de progression, lues dans Data/ :
 * - Niveaux.csv (Niveau;XP;Points) : XP pour passer au niveau suivant (vide au dernier), points à placer gagnés
 *   en atteignant ce niveau. Le niveau maximum est la dernière ligne.
 * - Stats.csv (Id;Nom;Classe;A0;AMax;Unite) : pour chaque classe (C, B, T, S, ou * pour toutes), valeur d'une stat
 *   avec 0 point et avec le maximum de points (GetMaxPoints) ; le jeu calcule entre les deux.
 * - Reprise.csv (De;A;Objet;Quantite) : prix pour reprendre un point, par palier de points déjà repris avec cette
 *   armure (A vide = sans fin) ; Objet = CREDITS ou l'id d'un objet du jeu.
 * Chaque avion (classe) a son niveau ; pas de niveau de joueur.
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

	/** Points au niveau maximum : une stat avec tous ces points vaut sa valeur AMax. */
	int32 GetMaxPoints() const { return GetPointsAtLevel(GetMaxLevel()); }

	/** La stat pour cette classe (ligne de la classe, sinon ligne « * »). */
	const FIkkiStatDefinition& GetStat(TCHAR Class, EIkkiStat Stat) const;

	/** Valeur d'une stat pour cette classe avec ce nombre de points. */
	float GetStatValue(TCHAR Class, EIkkiStat Stat, int32 Points) const;

	/** Prix du prochain point repris, quand on en a déjà repris RefundedSoFar avec cette armure. */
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

	struct FClassStats
	{
		FIkkiStatDefinition Stats[IkkiStatCount];
	};

	/** Clé : lettre de la classe, ou '*'. */
	TMap<TCHAR, FClassStats> StatsByClass;
};
