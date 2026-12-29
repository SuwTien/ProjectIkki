#include "Progression/IkkiBonusStats.h"

#include "Core/IkkiNumberText.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	/** Dans l'ordre de EIkkiBonusStat. */
	const TCHAR* const BonusStatIds[IkkiBonusStatCount] = {
		TEXT("ATTAQUE"), TEXT("PRECISION"), TEXT("CADENCE"), TEXT("EVASION"), TEXT("DEFENSE"), TEXT("VIE"), TEXT("BOUCLIER"), TEXT("FLUX"),
		TEXT("VITESSE"), TEXT("MANIABILITE"), TEXT("ANGLE"), TEXT("PORTEE") };

	/** Celles que Stats.csv ne connaît pas, à partir de Speed. */
	const TCHAR* const PartStatNames[IkkiBonusStatCount - IkkiStatCount] = {
		TEXT("Vitesse"), TEXT("Maniabilit\u00E9"), TEXT("Angle de vis\u00E9e"), TEXT("Port\u00E9e") };
}

const TCHAR* IkkiBonusStats::GetId(EIkkiBonusStat Stat)
{
	return BonusStatIds[static_cast<int32>(Stat)];
}

TOptional<EIkkiBonusStat> IkkiBonusStats::Find(const FString& Id)
{
	for (int32 Index = 0; Index < IkkiBonusStatCount; ++Index)
	{
		if (Id.Equals(BonusStatIds[Index], ESearchCase::IgnoreCase))
		{
			return static_cast<EIkkiBonusStat>(Index);
		}
	}
	return TOptional<EIkkiBonusStat>();
}

FString IkkiBonusStats::GetName(EIkkiBonusStat Stat, const UIkkiProgressionRules& Rules)
{
	const int32 Index = static_cast<int32>(Stat);
	return Index < IkkiStatCount ? Rules.GetStat(static_cast<EIkkiStat>(Index)).Name : FString(PartStatNames[Index - IkkiStatCount]);
}

FString IkkiBonusStats::GetUnit(EIkkiBonusStat Stat, const UIkkiProgressionRules& Rules)
{
	const int32 Index = static_cast<int32>(Stat);
	return Index < IkkiStatCount ? Rules.GetStat(static_cast<EIkkiStat>(Index)).Unit : FString(TEXT("%"));
}

FString IkkiBonusStats::MakeValueText(EIkkiBonusStat Stat, float Value, const UIkkiProgressionRules& Rules)
{
	const int32 Index = static_cast<int32>(Stat);
	const float Sign = Index < IkkiStatCount ? Rules.GetStat(static_cast<EIkkiStat>(Index)).ShownSign : 1.f;
	return IkkiNumberText::WithUnit(IkkiNumberText::MakeSigned(Value * Sign), GetUnit(Stat, Rules));
}

FString IkkiBonusStats::MakeBonusText(EIkkiBonusStat Stat, const FIkkiBonusTotals& Totals, const UIkkiProgressionRules& Rules)
{
	const float Total = Totals.Get(Stat);
	return FMath::IsNearlyZero(Total) ? FString() : MakeValueText(Stat, Total, Rules);
}
