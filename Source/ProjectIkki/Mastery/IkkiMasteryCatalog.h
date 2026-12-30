#pragma once

#include "CoreMinimal.h"
#include "Mastery/IkkiMasteryDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiMasteryCatalog.generated.h"

struct FIkkiItemDefinition;

/**
 * Les maîtrises (niveaux gagnés à l'usage), lues au démarrage dans Data/Maitrises.csv, et l'XP de chaque niveau dans
 * Data/NiveauxMaitrise.csv (Niveau;XP : l'XP pour passer au suivant ; le dernier niveau du tableau est le maximum).
 */
UCLASS()
class PROJECTIKKI_API UIkkiMasteryCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Toutes, dans l'ordre du fichier. */
	const TArray<FIkkiMasteryDefinition>& GetAll() const { return Masteries; }

	const FIkkiMasteryDefinition* Find(FName Id) const;

	/** La maîtrise qui monte avec cette compétence, ou nullptr. */
	const FIkkiMasteryDefinition* FindForSkill(FName SkillId) const;

	/** La maîtrise qui monte avec cette source, ou nullptr. */
	const FIkkiMasteryDefinition* FindForSource(EIkkiMasterySource Source) const;

	/** La maîtrise qui monte avec ce canon ou ce missile, selon ses classes d'avion, ou nullptr. */
	const FIkkiMasteryDefinition* FindForWeapon(const FIkkiItemDefinition& Weapon) const;

	/** 0 si le tableau manque : les maîtrises ne montent alors pas. */
	int32 GetMaxLevel() const { return XpToNext.Num(); }

	/** XP pour passer de ce niveau au suivant (0 au maximum). */
	float GetXpToNext(int32 Level) const { return XpToNext.IsValidIndex(Level) ? XpToNext[Level] : 0.f; }

	/** Ce que rapporte cette maîtrise à ce niveau : monte régulièrement, la moitié à mi-chemin. */
	FIkkiMasteryBonus GetBonus(const FIkkiMasteryDefinition& Mastery, int32 Level) const;

private:
	void ReadMasteries();
	void ReadLevels();

	TArray<FIkkiMasteryDefinition> Masteries;
	/** Case 0 : du niveau 0 au niveau 1. */
	TArray<float> XpToNext;
};
