#include "Flight/IkkiHullCatalog.h"

#include "Core/IkkiCsv.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiHulls, Log, All);

namespace
{
	/** Colonnes de Avions.csv. */
	enum EHullColumn : int32 { ColumnHullId, ColumnHullMesh, ColumnHullLength, HullColumnCount };
}

void UIkkiHullCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Avions.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < HullColumnCount || Fields[ColumnHullId].IsEmpty())
		{
			continue;
		}
		FIkkiHullDefinition& Hull = Hulls.AddDefaulted_GetRef();
		Hull.Id = FName(*Fields[ColumnHullId]);
		Hull.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Fields[ColumnHullMesh]));
		Hull.Length = IkkiCsv::ParseFloat(Fields[ColumnHullLength]);
	}
	UE_LOG(LogIkkiHulls, Log, TEXT("%d modeles d'avion lus"), Hulls.Num());
}

const FIkkiHullDefinition* UIkkiHullCatalog::Find(FName Id) const
{
	return Hulls.FindByPredicate([Id](const FIkkiHullDefinition& Hull) { return Hull.Id == Id; });
}
