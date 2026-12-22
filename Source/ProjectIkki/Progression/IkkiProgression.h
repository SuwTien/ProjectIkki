#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Progression/IkkiProgressionSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiProgression.generated.h"

DECLARE_MULTICAST_DELEGATE(FIkkiOnProgressionChanged);

/**
 * Progression du joueur, gardée sur le PC : chaque avion (classe) a son niveau (1 à NiveauMax) et son expérience.
 * Chaque niveau donne des points (Niveaux.csv, 5 par niveau) à placer dans les stats (attaque, défense, évasion, vie) ;
 * la répartition est gardée pour chaque armure et revient quand on la remonte. Les compétences montent seules
 * avec le niveau de l'avion.
 */
UCLASS()
class PROJECTIKKI_API UIkkiProgression : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetLevel(TCHAR Class) const;
	int32 GetXp(TCHAR Class) const;

	/** Ajoute de l'expérience à une classe ; renvoie le nombre de niveaux gagnés. */
	int32 AddXp(TCHAR Class, int32 Amount);

	/** Points pas encore placés pour cette armure (de cette classe). */
	int32 GetFreePoints(FName ArmorId, TCHAR Class) const;

	/** Points placés dans une stat pour cette armure. */
	int32 GetStatPoints(FName ArmorId, EIkkiStat Stat) const;

	/** Place un point libre dans une stat. */
	bool AddPoint(FName ArmorId, TCHAR Class, EIkkiStat Stat);

	enum class ERefundResult : uint8 { Refunded, NoPoint, CannotPay };

	/** Prix du prochain point repris avec cette armure. */
	FIkkiRefundCost GetNextRefundCost(FName ArmorId) const;

	/** Reprend un point placé dans une stat, contre son prix (crédits ou objet du sac). */
	ERefundResult RefundPoint(FName ArmorId, EIkkiStat Stat);

	FIkkiOnProgressionChanged OnChanged;

private:
	const FIkkiClassProgress* FindClass(TCHAR Class) const;
	FIkkiStatAllocation& GetAllocation(FName ArmorId);
	const FIkkiStatAllocation* FindAllocation(FName ArmorId) const;
	void Load();
	void Save() const;
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Reload();

	UPROPERTY()
	TObjectPtr<UIkkiProgressionSave> Saved;
};
