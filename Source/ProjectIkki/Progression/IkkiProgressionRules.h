#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiProgressionRules.generated.h"

/**
 * Règles de progression, lues dans Data/ : Niveaux.csv (Niveau;XP : expérience pour passer au niveau suivant)
 * et Stats.csv (Id;Nom;A0;AMax;Unite : valeur d'une stat avec 0 point et avec le maximum de points).
 * Chaque niveau de classe donne 1 point de classe et 1 point de joueur : au maximum, NiveauMax points de classe
 * et 4 x NiveauMax points de joueur, soit 5 x NiveauMax points sur un avion (500 pour 100 niveaux).
 */
UCLASS()
class PROJECTIKKI_API UIkkiProgressionRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetMaxLevel() const { return XpToNext.Num() + 1; }

	/** Expérience pour passer du niveau Level au suivant (0 au niveau maximum). */
	int32 GetXpToNext(int32 Level) const;

	/** Points qu'un avion peut avoir au maximum dans ses stats (classe + joueur). */
	int32 GetMaxPoints() const;

	const FIkkiStatDefinition& GetStat(EIkkiStat Stat) const { return Stats[static_cast<int32>(Stat)]; }

	/** Valeur d'une stat avec ce nombre de points (entre la valeur à 0 et celle au maximum). */
	float GetStatValue(EIkkiStat Stat, int32 Points) const;

private:
	void ReadLevels();
	void ReadStats();

	/** Index = niveau - 1. */
	TArray<int32> XpToNext;
	FIkkiStatDefinition Stats[IkkiStatCount];
};
