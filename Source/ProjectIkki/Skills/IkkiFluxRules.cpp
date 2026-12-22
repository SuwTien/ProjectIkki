#include "Skills/IkkiFluxRules.h"

#include "Core/IkkiCsv.h"

namespace
{
	/** Recharge si la classe n'est pas dans le tableau. */
	constexpr float FluxFallbackRecharge = 5.f;
}

void UIkkiFluxRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Flux.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < 2 || Fields[0].IsEmpty())
		{
			continue;
		}
		const float Recharge = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[1]));
		for (const TCHAR Class : Fields[0].ToUpper())
		{
			RechargeByClass.Add(Class, Recharge);
		}
	}
}

float UIkkiFluxRules::GetRecharge(TCHAR Class) const
{
	if (const float* Recharge = RechargeByClass.Find(Class))
	{
		return *Recharge;
	}
	const float* AllClasses = RechargeByClass.Find(TEXT('*'));
	return AllClasses ? *AllClasses : FluxFallbackRecharge;
}
