#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Progression/IkkiProgressionSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiProgression.generated.h"

DECLARE_MULTICAST_DELEGATE(FIkkiOnProgressionChanged);

/**
 * Progression du pilote, gardée sur le PC : un seul niveau, quel que soit l'avion, et une seule répartition de points
 * (Niveaux.csv, 1 par niveau) entre les huit stats. Chaque avion fait rapporter ces points plus ou moins
 * (UIkkiShipSheets). Le niveau du pilote ouvre les vaisseaux et les compétences.
 */
UCLASS()
class PROJECTIKKI_API UIkkiProgression : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetLevel() const { return Saved->Pilot.Level; }
	int32 GetXp() const { return Saved->Pilot.Xp; }

	/** Ajoute de l'expérience ; renvoie le nombre de niveaux gagnés. */
	int32 AddXp(int32 Amount);

	/** Points pas encore placés. */
	int32 GetFreePoints() const;

	/** Points placés dans une stat. */
	int32 GetStatPoints(EIkkiStat Stat) const;

	/** Place un point libre dans une stat. */
	bool AddPoint(EIkkiStat Stat);

	enum class ERefundResult : uint8 { Refunded, NoPoint, CannotPay };

	/** Prix du prochain point repris. */
	FIkkiRefundCost GetNextRefundCost() const;

	/** Reprend un point placé dans une stat, contre son prix (crédits ou objet du sac). */
	ERefundResult RefundPoint(EIkkiStat Stat);

	FIkkiOnProgressionChanged OnChanged;

private:
	void Load();
	/** Sauvegarde d'avant le niveau unique : le pilote prend son meilleur niveau de classe, tous ses points sont à replacer. */
	void ConvertClassLevels();
	void Save() const;
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Reload();

	UPROPERTY()
	TObjectPtr<UIkkiProgressionSave> Saved;
};
