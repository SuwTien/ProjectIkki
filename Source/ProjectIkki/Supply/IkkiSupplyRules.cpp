#include "Supply/IkkiSupplyRules.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiSupply, Log, All);

namespace
{
	enum ESupplyColumn : int32 { SupplyColElement, SupplyColClass, SupplyColMaximum, SupplyColPrice, SupplyColumnCount, SupplyColRecharge = SupplyColumnCount };

	/** Mots de la colonne Element, dans l'ordre de EIkkiSupply. */
	const TCHAR* const SupplyWords[IkkiSupplyCount] = { TEXT("VIE"), TEXT("BOUCLIER"), TEXT("FLUX"), TEXT("CANON"), TEXT("MISSILE") };
}

void UIkkiSupplyRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Ravitaillement.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < SupplyColumnCount || Fields[SupplyColElement].IsEmpty())
		{
			continue;
		}
		int32 Supply = 0;
		while (Supply < IkkiSupplyCount && !Fields[SupplyColElement].Equals(SupplyWords[Supply], ESearchCase::IgnoreCase))
		{
			++Supply;
		}
		if (Supply == IkkiSupplyCount)
		{
			UE_LOG(LogIkkiSupply, Warning, TEXT("Ravitaillement.csv : élément « %s » inconnu"), *Fields[SupplyColElement]);
			continue;
		}
		FIkkiSupplyRule Rule;
		Rule.Maximum = FMath::Max(0, FCString::Atoi(*Fields[SupplyColMaximum]));
		Rule.FullPrice = FMath::Max(0, FCString::Atoi(*Fields[SupplyColPrice]));
		// Colonne facultative.
		Rule.Recharge = Fields.IsValidIndex(SupplyColRecharge) ? FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[SupplyColRecharge])) : 0.f;
		for (const TCHAR Class : Fields[SupplyColClass].ToUpper())
		{
			Rules[Supply].Add(Class, Rule);
		}
	}
}

FIkkiSupplyRule UIkkiSupplyRules::Get(EIkkiSupply Supply, const FString& Classes) const
{
	const TMap<TCHAR, FIkkiSupplyRule>& ByClass = Rules[static_cast<int32>(Supply)];
	for (const TCHAR Class : Classes)
	{
		if (const FIkkiSupplyRule* Rule = ByClass.Find(Class))
		{
			return *Rule;
		}
	}
	return ByClass.FindRef(TEXT('*'));
}
