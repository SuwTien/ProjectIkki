#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"

class UIkkiProgressionRules;

/** Tout ce qu'un préfixe, un suffixe ou un enchantement peut améliorer : les huit stats du pilote (même ordre que EIkkiStat), puis ce qui n'existe que sur les pièces. */
enum class EIkkiBonusStat : uint8
{
	Attack,
	Precision,
	FireRate,
	Evasion,
	Defense,
	Health,
	Shield,
	Flux,
	/** % des vitesses du moteur. */
	Speed,
	/** % des angles du moteur. */
	Handling,
	/** % de l'angle de visée d'une arme. */
	Angle,
	/** % de la portée d'une arme, ou du ciblage pour les autres pièces. */
	Range,
	Count
};

inline constexpr int32 IkkiBonusStatCount = static_cast<int32>(EIkkiBonusStat::Count);
static_assert(static_cast<int32>(EIkkiBonusStat::Speed) == IkkiStatCount, "Les stats du pilote d'abord, dans l'ordre de EIkkiStat");

/** Un total par stat : les bonus s'additionnent. */
struct FIkkiBonusTotals
{
	float Values[IkkiBonusStatCount] = {};

	float Get(EIkkiBonusStat Stat) const { return Values[static_cast<int32>(Stat)]; }
	float Get(EIkkiStat Stat) const { return Values[static_cast<int32>(Stat)]; }
	void Add(EIkkiBonusStat Stat, float Value) { Values[static_cast<int32>(Stat)] += Value; }
};

/** Mots des tableaux (« ATTAQUE », « ANGLE »...) et noms affichés de ces stats. */
namespace IkkiBonusStats
{
	PROJECTIKKI_API const TCHAR* GetId(EIkkiBonusStat Stat);

	/** Stat d'un mot de tableau, sans tenir compte des majuscules ; vide si le mot est inconnu. */
	PROJECTIKKI_API TOptional<EIkkiBonusStat> Find(const FString& Id);

	/** Nom affiché : celui de Data/Stats.csv pour les stats du pilote. */
	PROJECTIKKI_API FString GetName(EIkkiBonusStat Stat, const UIkkiProgressionRules& Rules);

	/** « +3 % », « +20 », et « -5 % » pour la réact, qui enlève du temps (FIkkiStatDefinition::ShownSign). */
	PROJECTIKKI_API FString MakeValueText(EIkkiBonusStat Stat, float Value, const UIkkiProgressionRules& Rules);
	/** Le même, vide si le total est nul : ce qui s'écrit en vert à côté d'une stat. */
	PROJECTIKKI_API FString MakeBonusText(EIkkiBonusStat Stat, const FIkkiBonusTotals& Totals, const UIkkiProgressionRules& Rules);
	PROJECTIKKI_API FString GetUnit(EIkkiBonusStat Stat, const UIkkiProgressionRules& Rules);

	/** Valeur pour un objet de ce niveau, entre celle du niveau 1 et celle du niveau 100 des tableaux. */
	inline float ScaleToLevel(float AtLevel1, float AtLevel100, int32 ItemLevel)
	{
		return FMath::Lerp(AtLevel1, AtLevel100, FMath::Clamp((ItemLevel - 1) / 99.f, 0.f, 1.f));
	}

	/** Un chiffre après la virgule, comme à l'écran : ce qu'on lit est ce qui compte en vol. */
	inline float Round(float Value)
	{
		return FMath::RoundToFloat(Value * 10.f) / 10.f;
	}
}
