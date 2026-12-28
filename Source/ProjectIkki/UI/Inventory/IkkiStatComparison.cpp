#include "UI/Inventory/IkkiStatComparison.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiItemEffects.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	/** Vitesse, maniabilité et poids tournent autour de 100 : leur barre part de là pour que l'écart se voie. */
	constexpr float CompareFlightFloor = 50.f;

	/** Rendement montré pour ce nombre de points : pour un seul, les écarts entre vaisseaux seraient trop petits à lire. */
	constexpr int32 ComparePoints = 10;

	/** Toujours les mêmes stats, dans le même ordre, quel que soit le vaisseau. */
	TArray<FIkkiStatBar> MakeShipBars(const UIkkiShipSheets& Sheets, const UIkkiProgressionRules& Rules, FName ShipId)
	{
		const FIkkiShipSheet& Sheet = Sheets.Get(ShipId);
		TArray<FIkkiStatBar> Bars;
		auto Add = [&Bars](const FString& Name, float Value, const FString& Unit, float Floor = 0.f) -> FIkkiStatBar&
		{
			FIkkiStatBar& Bar = Bars.AddDefaulted_GetRef();
			Bar.Name = Name;
			Bar.Value = Value;
			Bar.Unit = Unit;
			Bar.Range = FFloatInterval(Floor, Floor);
			return Bar;
		};
		auto AddPointStat = [&](EIkkiStat Stat) -> FIkkiStatBar&
		{
			const FIkkiStatDefinition& Definition = Rules.GetStat(Stat);
			FIkkiStatBar& Bar = Add(Definition.Name, Sheet.GetBase(Stat), Definition.Unit);
			const float Bonus = Sheets.GetPointsBonus(ShipId, Stat, ComparePoints);
			Bar.ShownSign = Definition.ShownSign;
			Bar.Extra = Bonus > 0.f ? IkkiNumberText::WithPercent(IkkiNumberText::MakeSigned(Bonus * Definition.ShownSign), Definition.Unit) : FString();
			return Bar;
		};
		AddPointStat(EIkkiStat::Attack).Group = TEXT("Combat");
		AddPointStat(EIkkiStat::Precision);
		AddPointStat(EIkkiStat::FireRate);
		AddPointStat(EIkkiStat::Health).Group = TEXT("Survie");
		AddPointStat(EIkkiStat::Shield);
		AddPointStat(EIkkiStat::Evasion);
		AddPointStat(EIkkiStat::Defense);
		Add(TEXT("Vitesse"), Sheet.Speed, TEXT("%"), CompareFlightFloor).Group = TEXT("Vol et Flux");
		Add(TEXT("Maniabilit\u00E9"), Sheet.Handling, TEXT("%"), CompareFlightFloor);
		Add(TEXT("Poids"), Sheet.Weight, FString(), CompareFlightFloor).bLowerIsBetter = true;
		AddPointStat(EIkkiStat::Flux);
		Add(TEXT("Recharge du Flux"), Sheet.FluxRecharge, TEXT("/s"));
		Add(TEXT("Soins"), Sheet.Healing, TEXT("%"));
		return Bars;
	}

	/** Les effets d'une pièce ; ceux d'un tableau (seul le moteur en a un) sont rangés par colonne, puis viennent ceux de son boost. */
	TArray<FIkkiStatBar> MakePartBars(const FIkkiItemDefinition& Item)
	{
		const TArray<FIkkiItemEffect> Effects = IkkiItemEffects::GetEffects(Item);
		TArray<FString> Columns;
		for (const FIkkiItemEffect& Effect : Effects)
		{
			Columns.AddUnique(Effect.Column);
		}
		TArray<FIkkiStatBar> Bars;
		for (const FString& Column : Columns)
		{
			const int32 FirstOfGroup = Bars.Num();
			for (const FIkkiItemEffect& Effect : Effects)
			{
				if (Effect.Column == Column)
				{
					FIkkiStatBar& Bar = Bars.AddDefaulted_GetRef();
					Bar.Name = Effect.Name;
					Bar.Value = Effect.Value;
					Bar.Unit = Effect.Unit;
					Bar.Text = Effect.Text;
					Bar.bLowerIsBetter = Effect.bLowerIsBetter;
				}
			}
			if (Columns.Num() > 1)
			{
				Bars[FirstOfGroup].Group = Column.IsEmpty() ? FString(TEXT("R\u00E9serve de boost")) : Column;
			}
		}
		return Bars;
	}

	/** Les barres d'un objet : toujours dans le même ordre pour un même type, mais deux missiles n'ont pas forcément les mêmes. */
	TArray<FIkkiStatBar> MakeComparedBars(const UGameInstance& GameInstance, const FIkkiItemDefinition& Item)
	{
		if (Item.Type != EIkkiItemType::Ship)
		{
			return MakePartBars(Item);
		}
		return MakeShipBars(*GameInstance.GetSubsystem<UIkkiShipSheets>(), *GameInstance.GetSubsystem<UIkkiProgressionRules>(), Item.Id);
	}

	/** La même stat chez un autre objet (même groupe : la ligne « Bas » d'un moteur existe en vitesse et en angle). */
	const FIkkiStatBar* FindSameBar(const TArray<FIkkiStatBar>& Bars, const TArray<FIkkiStatBar>& Others, int32 Index)
	{
		if (Others.IsValidIndex(Index) && Others[Index].Name == Bars[Index].Name)
		{
			return &Others[Index];
		}
		return Others.FindByPredicate([&](const FIkkiStatBar& Other) { return Other.Name == Bars[Index].Name; });
	}
}

FIkkiStatBarSheet IkkiStatComparison::Make(const UGameInstance* GameInstance, FName ItemId)
{
	FIkkiStatBarSheet Sheet;
	const UIkkiInventory* Inventory = GameInstance ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	const UIkkiItemCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiItemCatalog>() : nullptr;
	const FIkkiItemDefinition* Item = Catalog ? Catalog->Find(ItemId) : nullptr;
	if (!Inventory || !Item)
	{
		return Sheet;
	}
	const bool bShip = Item->Type == EIkkiItemType::Ship;
	Sheet.Title = bShip ? TEXT("Stats du vaisseau") : TEXT("Stats");
	Sheet.ValueTitle = bShip ? TEXT("Avion") : TEXT("Valeur");
	Sheet.ExtraTitle = bShip ? FString::Printf(TEXT("%d points"), ComparePoints) : FString();
	Sheet.Bars = MakeComparedBars(*GameInstance, *Item);
	if (Sheet.Bars.IsEmpty())
	{
		Sheet.Caption = IkkiItemEffects::GetEffectText(*Item); // Matériau, ou « Effet à venir ».
		return Sheet;
	}

	// Une pièce d'une autre classe ne se compare pas : on ne pourrait pas la monter.
	const bool bFits = bShip || Inventory->FitsAircraft(*Item);
	const FIkkiItemDefinition* Own = bFits ? Inventory->GetItem({ EIkkiSlotPlace::Equipment, static_cast<int32>(Item->Type) }) : nullptr;
	if (!bFits)
	{
		Sheet.Caption = TEXT("Ne va pas sur l'avion que tu pilotes");
	}
	else if (!Own)
	{
		Sheet.Caption = TEXT("Rien n'est mont\u00E9 \u00E0 cette place");
	}
	else if (Own->Id == Item->Id)
	{
		Sheet.Caption = bShip ? TEXT("C'est le mod\u00E8le que tu pilotes") : TEXT("C'est ce que tu as mont\u00E9");
	}
	else
	{
		const FString OwnName = Own->Name + TEXT(" ") + IkkiLevelText::Make(Own->Level);
		Sheet.Caption = bShip ? FString::Printf(TEXT("Compar\u00E9 \u00E0 ton %s, sans pi\u00E8ces ni points"), *OwnName)
			: FString::Printf(TEXT("Compar\u00E9 \u00E0 ce que tu as mont\u00E9 : %s"), *OwnName);
	}

	const TArray<FIkkiStatBar> OwnBars = Own ? MakeComparedBars(*GameInstance, *Own) : TArray<FIkkiStatBar>();
	for (int32 Index = 0; Index < Sheet.Bars.Num(); ++Index)
	{
		if (const FIkkiStatBar* OwnBar = FindSameBar(Sheet.Bars, OwnBars, Index))
		{
			Sheet.Bars[Index].Own = OwnBar->Value;
		}
	}
	// Bouts de chaque barre : le moins bon et le meilleur du même type.
	for (const FIkkiItemDefinition& Other : Catalog->GetAll())
	{
		if (Other.Type != Item->Type)
		{
			continue;
		}
		const TArray<FIkkiStatBar> OtherBars = MakeComparedBars(*GameInstance, Other);
		for (int32 Index = 0; Index < Sheet.Bars.Num(); ++Index)
		{
			if (const FIkkiStatBar* OtherBar = FindSameBar(Sheet.Bars, OtherBars, Index))
			{
				Sheet.Bars[Index].Range.Include(OtherBar->Value);
			}
		}
	}
	return Sheet;
}
