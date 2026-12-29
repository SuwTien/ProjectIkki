#include "Inventory/IkkiShipSheets.h"

#include "Core/IkkiCsv.h"
#include "Engine/GameInstance.h"
#include "Progression/IkkiProgressionRules.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiShipSheets, Log, All);

namespace
{
	/** Colonnes de Fiches.csv : l'Id, les huit stats (ordre de EIkkiStat), le vol et le soin, puis les huit coefficients et la lourdeur. */
	enum ESheetColumn : int32
	{
		SheetColId,
		SheetColFirstBase,
		SheetColFluxRecharge = SheetColFirstBase + IkkiStatCount,
		SheetColWeight,
		SheetColSpeed,
		SheetColHandling,
		SheetColHealing,
		SheetColFirstCoefficient,
		SheetColHeaviness = SheetColFirstCoefficient + IkkiStatCount
	};

	/** Poids, vitesse, maniabilité et lourdeur : jamais à zéro, l'avion ne volerait plus. */
	constexpr float SheetMinPercent = 10.f;

	/** Remplace la valeur par défaut si la case est remplie. */
	void ReadSheetField(const TArray<FString>& Fields, int32 Column, float& Value)
	{
		if (Fields.IsValidIndex(Column) && !Fields[Column].IsEmpty())
		{
			Value = IkkiCsv::ParseFloat(Fields[Column]);
		}
	}
}

void UIkkiShipSheets::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiProgressionRules>();
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Fiches.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.IsEmpty() || Fields[SheetColId].IsEmpty())
		{
			continue;
		}
		FIkkiShipSheet Sheet;
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			ReadSheetField(Fields, SheetColFirstBase + Index, Sheet.Base[Index]);
			ReadSheetField(Fields, SheetColFirstCoefficient + Index, Sheet.Coefficient[Index]);
		}
		ReadSheetField(Fields, SheetColFluxRecharge, Sheet.FluxRecharge);
		ReadSheetField(Fields, SheetColWeight, Sheet.Weight);
		ReadSheetField(Fields, SheetColSpeed, Sheet.Speed);
		ReadSheetField(Fields, SheetColHandling, Sheet.Handling);
		ReadSheetField(Fields, SheetColHealing, Sheet.Healing);
		ReadSheetField(Fields, SheetColHeaviness, Sheet.Heaviness);
		Sheet.FluxRecharge = FMath::Max(0.f, Sheet.FluxRecharge);
		Sheet.Weight = FMath::Max(SheetMinPercent, Sheet.Weight);
		Sheet.Speed = FMath::Max(SheetMinPercent, Sheet.Speed);
		Sheet.Handling = FMath::Max(SheetMinPercent, Sheet.Handling);
		Sheet.Heaviness = FMath::Max(SheetMinPercent, Sheet.Heaviness);
		Sheets.Add(FName(*Fields[SheetColId]), Sheet);
	}
	UE_LOG(LogIkkiShipSheets, Log, TEXT("%d fiches d'avion lues"), Sheets.Num());
}

const FIkkiShipSheet& UIkkiShipSheets::Get(FName ShipId) const
{
	const FIkkiShipSheet* Sheet = Sheets.Find(ShipId);
	return Sheet ? *Sheet : DefaultSheet;
}

float UIkkiShipSheets::GetPointsBonus(FName ShipId, EIkkiStat Stat, int32 Points) const
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	return Rules ? Points * Rules->GetStat(Stat).ValuePerPoint * Get(ShipId).GetCoefficient(Stat) : 0.f;
}

float UIkkiShipSheets::GetStatValue(FName ShipId, EIkkiStat Stat, int32 Points) const
{
	return Get(ShipId).GetBase(Stat) + GetPointsBonus(ShipId, Stat, Points);
}
