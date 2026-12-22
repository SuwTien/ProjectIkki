#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Progression/IkkiProgressionSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiProgression.generated.h"

DECLARE_MULTICAST_DELEGATE(FIkkiOnProgressionChanged);

/**
 * Progression du joueur, gardée sur le PC : chaque classe a son niveau (1 à NiveauMax) et son expérience.
 * Chaque niveau de classe vaut 1 point de classe (pour cette classe) et 1 point de joueur (pour toutes).
 * Les points se placent dans les stats (attaque, défense, évasion, vie) ; la répartition est gardée pour
 * chaque armure et revient quand on la remonte. Les compétences montent seules avec le niveau de la classe.
 */
UCLASS()
class PROJECTIKKI_API UIkkiProgression : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	int32 GetLevel(TCHAR Class) const;
	int32 GetXp(TCHAR Class) const;

	/** Niveau de joueur : total des niveaux de classe gagnés = points de joueur gagnés. */
	int32 GetPlayerPoints() const;

	/** Ajoute de l'expérience à une classe ; renvoie le nombre de niveaux gagnés. */
	int32 AddXp(TCHAR Class, int32 Amount);

	/** Points libres pour cette armure (de classe : ceux de sa classe ; de joueur : communs). */
	int32 GetFreeClassPoints(FName ArmorId, TCHAR Class) const;
	int32 GetFreePlayerPoints(FName ArmorId) const;

	/** Points placés dans une stat pour cette armure (classe + joueur). */
	int32 GetStatPoints(FName ArmorId, EIkkiStat Stat) const;

	/** Place un point libre dans une stat : un point de classe s'il en reste, sinon un point de joueur. */
	bool AddPoint(FName ArmorId, TCHAR Class, EIkkiStat Stat);

	/** Rend tous les points de cette armure (gratuit). */
	void ResetPoints(FName ArmorId);

	FIkkiOnProgressionChanged OnChanged;

private:
	const FIkkiClassProgress* FindClass(TCHAR Class) const;
	FIkkiStatAllocation& GetAllocation(FName ArmorId);
	const FIkkiStatAllocation* FindAllocation(FName ArmorId) const;
	void Save() const;

	UPROPERTY()
	TObjectPtr<UIkkiProgressionSave> Saved;
};
