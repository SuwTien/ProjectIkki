#include "Flight/IkkiHullCatalog.h"

#include "Core/IkkiCsv.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiHulls, Log, All);

namespace
{
	/** Colonnes de Avions.csv. */
	enum EHullColumn : int32 { ColumnHullClass, ColumnHullMesh, ColumnHullLength, HullColumnCount };
}

void UIkkiHullCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Avions.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < HullColumnCount || Fields[ColumnHullClass].IsEmpty())
		{
			continue;
		}
		FIkkiHullDefinition& Hull = Hulls.AddDefaulted_GetRef();
		Hull.AircraftClass = Fields[ColumnHullClass][0];
		Hull.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Fields[ColumnHullMesh]));
		Hull.Length = IkkiCsv::ParseFloat(Fields[ColumnHullLength]);
	}
	UE_LOG(LogIkkiHulls, Log, TEXT("%d modeles d'avion lus"), Hulls.Num());
}

const FIkkiHullDefinition* UIkkiHullCatalog::Find(TCHAR AircraftClass) const
{
	return Hulls.FindByPredicate([AircraftClass](const FIkkiHullDefinition& Hull) { return Hull.AircraftClass == AircraftClass; });
}
