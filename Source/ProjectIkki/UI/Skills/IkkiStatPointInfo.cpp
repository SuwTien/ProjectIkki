#include "UI/Skills/IkkiStatPointInfo.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiInfoCard.h"

TOptional<FIkkiInfoCard> IkkiStatPointInfo::Make(const UGameInstance& GameInstance, EIkkiStat Stat)
{
	const UIkkiProgression* Progression = GameInstance.GetSubsystem<UIkkiProgression>();
	const UIkkiProgressionRules* Rules = GameInstance.GetSubsystem<UIkkiProgressionRules>();
	const UIkkiShipSheets* Sheets = GameInstance.GetSubsystem<UIkkiShipSheets>();
	const UIkkiInventory* Inventory = GameInstance.GetSubsystem<UIkkiInventory>();
	const UIkkiItemCatalog* Catalog = GameInstance.GetSubsystem<UIkkiItemCatalog>();
	if (!Progression || !Rules || !Sheets || !Inventory || !Catalog)
	{
		return TOptional<FIkkiInfoCard>();
	}
	const FIkkiStatDefinition& Definition = Rules->GetStat(Stat);
	const FName ShipId = Inventory->GetCurrentShipId();
	const FIkkiItemDefinition* Ship = Catalog->Find(ShipId);
	const FIkkiShipSheet& Sheet = Sheets->Get(ShipId);
	const int32 Points = Progression->GetStatPoints(Stat);
	const float Bonus = Sheets->GetPointsBonus(ShipId, Stat, Points);
	auto MakeText = [&Definition](float Value, bool bSigned)
	{
		// Un zéro s'écrit sans signe, même quand la stat s'écrit avec un moins.
		const float Shown = Value == 0.f ? 0.f : Value * Definition.ShownSign;
		return IkkiNumberText::WithUnit(bSigned ? IkkiNumberText::MakeSigned(Shown) : IkkiNumberText::Make(Shown), Definition.Unit);
	};

	FIkkiInfoCard Info;
	Info.Key = FString::Printf(TEXT("%d|%d|%s"), static_cast<int32>(Stat), Points, *ShipId.ToString());
	Info.Title = Definition.Name;
	Info.Subtitle = FString::Printf(TEXT("%d point%s"), Points, Points > 1 ? TEXT("s") : TEXT(""));
	if (Ship)
	{
		Info.Subtitle += FString::Printf(TEXT("\nSur ton avion : %s %s"), *Ship->Name, *IkkiLevelText::Make(Ship->Level));
	}
	Info.IconName = Definition.Icon;
	Info.IconColor = Definition.Color;
	Info.IconLetters = SIkkiItemSlot::MakeShortName(Definition.Name);
	FIkkiInfoLine& PointsLine = Info.Lines.Add_GetRef({ TEXT("Bonus de tes points"), MakeText(Bonus, true) });
	PointsLine.ValueColor = Bonus > 0.f ? IkkiUiStyle::Gain() : IkkiUiStyle::TextDim();
	Info.Lines.Add({ TEXT("Avion \u00E0 nu"), MakeText(Sheet.GetBase(Stat), false) });
	Info.Lines.Add_GetRef({ TEXT("Total, sans les pi\u00E8ces"), MakeText(Sheets->GetStatValue(ShipId, Stat, Points), false) }).bTotal = true;
	Info.Description = Definition.Description;
	Info.Notes.Add({ FString::Printf(TEXT("Cet avion multiplie tes points par %s"), *IkkiNumberText::Make(Sheet.GetCoefficient(Stat))) });
	if (!Definition.Note.IsEmpty())
	{
		Info.Notes.Add({ Definition.Note });
	}
	return Info;
}
