#include "Flight/IkkiHullCatalog.h"

#include "Core/IkkiCsv.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiHulls, Log, All);

namespace
{
	/** Colonnes de Avions.csv. */
	enum EHullColumn : int32 { ColumnHullId, ColumnHullMesh, ColumnHullLength, HullColumnCount };

	/** Colonnes de Reacteurs.csv. */
	enum ENozzleColumn : int32 { ColumnNozzleHull, ColumnNozzleX, ColumnNozzleY, ColumnNozzleZ, ColumnNozzleWidth, ColumnNozzleHeight, ColumnNozzleColor, NozzleColumnCount };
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
	ReadNozzles();
	UE_LOG(LogIkkiHulls, Log, TEXT("%d modeles d'avion lus"), Hulls.Num());
}

void UIkkiHullCatalog::ReadNozzles()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Reacteurs.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		FIkkiHullDefinition* Hull = Fields.Num() < NozzleColumnCount ? nullptr
			: Hulls.FindByPredicate([Id = FName(*Fields[ColumnNozzleHull])](const FIkkiHullDefinition& Other) { return Other.Id == Id; });
		if (!Hull)
		{
			continue;
		}
		FIkkiEngineNozzle& Nozzle = Hull->Nozzles.AddDefaulted_GetRef();
		Nozzle.Location = FVector(IkkiCsv::ParseFloat(Fields[ColumnNozzleX]), IkkiCsv::ParseFloat(Fields[ColumnNozzleY]), IkkiCsv::ParseFloat(Fields[ColumnNozzleZ]));
		Nozzle.Width = IkkiCsv::ParseFloat(Fields[ColumnNozzleWidth]);
		Nozzle.Height = IkkiCsv::ParseFloat(Fields[ColumnNozzleHeight]);
		Nozzle.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[ColumnNozzleColor]));
	}
}

const FIkkiHullDefinition* UIkkiHullCatalog::Find(FName Id) const
{
	return Hulls.FindByPredicate([Id](const FIkkiHullDefinition& Hull) { return Hull.Id == Id; });
}
