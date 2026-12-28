#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Data/IkkiItemInstance.h"
#include "Progression/IkkiBonusStats.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiAffixCatalog.generated.h"

/** Une stat améliorée par un préfixe ou un suffixe. */
struct FIkkiAffixGain
{
	EIkkiBonusStat Stat = EIkkiBonusStat::Attack;
	/** Tirage le plus bas et le plus haut, pour un objet de niveau 1 et de niveau 100. */
	float Min1 = 0.f;
	float Max1 = 0.f;
	float Min100 = 0.f;
	float Max100 = 0.f;

	/** Bonus donné par un tirage de 0 à 100. */
	float GetValue(int32 ItemLevel, uint8 Roll) const;
};

/** Un préfixe ou un suffixe : une ligne de Data/Affixes.csv. */
struct FIkkiAffix
{
	FName Id;
	/** Écrit après le nom de l'objet : « redoutable », « du Rôdeur ». */
	FString Name;
	bool bPrefix = true;
	TArray<EIkkiItemType> Types;
	/** Une stat, ou deux pour un hybride ; le même tirage vaut pour toutes. */
	TArray<FIkkiAffixGain> Gains;
	/** Fréquence par rapport aux autres du même objet. */
	float Weight = 1.f;
};

/**
 * Préfixes et suffixes, lus au démarrage dans Data/ :
 * - Affixes.csv (Id;Place;Nom;Force;Types;Poids, puis une ou deux fois Stat;MinLv1;MaxLv1;MinLv100;MaxLv100) : Place = PREFIXE ou SUFFIXE,
 *   Force = pour s'y retrouver dans Excel (non lue), Types séparés par « + », Stat = un mot de IkkiBonusStats.
 * - ChancesAffixes.csv (Source;Prefixe;Suffixe) : chances en % d'en avoir un, selon d'où vient l'objet (BUTIN, ATELIER).
 */
UCLASS()
class PROJECTIKKI_API UIkkiAffixCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** L'affixe de cet identifiant à cette place, s'il va sur ce type d'objet ; sinon nullptr. */
	const FIkkiAffix* Find(FName Id, bool bPrefix, EIkkiItemType Type) const;

	/** Sources de ChancesAffixes.csv. */
	static FName GetLootSource();
	static FName GetWorkshopSource();

	/** Tire au hasard un préfixe (ou un suffixe) et sa qualité, à la place de l'ancien. Faux si aucun ne va sur ce type d'objet. */
	bool Roll(bool bPrefix, EIkkiItemType Type, FIkkiItemBonuses& Bonuses) const;

	/** Un nouvel exemplaire de cet objet, avec parfois un préfixe ou un suffixe selon ChancesAffixes.csv (0 aujourd'hui : ils viennent des cartes, IkkiAffixCards). */
	FIkkiItemInstance MakeItem(const FIkkiItemDefinition& Item, FName Source) const;

private:
	void ReadAffixes();
	void ReadChances();
	/** Tire un affixe de cette place selon les poids, ou nullptr si aucun ne va. */
	const FIkkiAffix* Pick(bool bPrefix, EIkkiItemType Type) const;

	struct FChances
	{
		float Prefix = 0.f;
		float Suffix = 0.f;
	};

	TArray<FIkkiAffix> Affixes;
	TMap<FName, FChances> Chances;
};
