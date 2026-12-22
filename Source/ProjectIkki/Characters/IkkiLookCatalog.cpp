#include "Characters/IkkiLookCatalog.h"

#include "Animation/AnimInstance.h"
#include "Core/IkkiCsv.h"
#include "Engine/SkeletalMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiLooks, Log, All);

namespace
{
	/** Colonnes de Personnages.csv. */
	enum ELookColumn : int32 { ColumnLookId, ColumnLookName, ColumnLookMesh, ColumnLookAnimation, LookColumnCount };
}

void UIkkiLookCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Personnages.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() < LookColumnCount || Fields[ColumnLookId].IsEmpty())
		{
			continue;
		}
		FIkkiCharacterLook& Look = Looks.AddDefaulted_GetRef();
		Look.Id = FName(*Fields[ColumnLookId]);
		Look.Name = Fields[ColumnLookName];
		Look.Mesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(Fields[ColumnLookMesh]));
		Look.Animation = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(Fields[ColumnLookAnimation]));
	}
	UE_LOG(LogIkkiLooks, Log, TEXT("%d personnages lus"), Looks.Num());
}

const FIkkiCharacterLook* UIkkiLookCatalog::Find(FName Id) const
{
	return Looks.FindByPredicate([Id](const FIkkiCharacterLook& Look) { return Look.Id == Id; });
}

const FIkkiCharacterLook* UIkkiLookCatalog::FindOrDefault(FName Id) const
{
	const FIkkiCharacterLook* Look = Find(Id);
	return Look || Looks.IsEmpty() ? Look : &Looks[0];
}
