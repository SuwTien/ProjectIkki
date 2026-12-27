#include "Progression/IkkiProgression.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiProgressionRules.h"

void UIkkiProgression::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiProgressionRules>();
	Collection.InitializeDependency<UIkkiInventory>();
	Collection.InitializeDependency<UIkkiCharacterRoster>();
	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiProgression::Reload);
}

void UIkkiProgression::Load()
{
	Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadOrCreateSave<UIkkiProgressionSave>(IkkiCharacterSaves::Progression);
	Saved->PilotPoints.Points.SetNumZeroed(IkkiStatCount);
	if (!Saved->bHasPilot)
	{
		ConvertClassLevels();
	}
}

void UIkkiProgression::ConvertClassLevels()
{
	for (const TPair<FString, FIkkiClassProgress>& Class : Saved->Classes)
	{
		const FIkkiClassProgress& Progress = Class.Value;
		if (Progress.Level > Saved->Pilot.Level || (Progress.Level == Saved->Pilot.Level && Progress.Xp > Saved->Pilot.Xp))
		{
			Saved->Pilot = Progress;
		}
	}
	Saved->bHasPilot = true;
	if (!Saved->Classes.IsEmpty())
	{
		Save(); // Un personnage neuf n'a rien à enregistrer.
	}
}

void UIkkiProgression::Reload()
{
	Load();
	OnChanged.Broadcast();
}

int32 UIkkiProgression::AddXp(int32 Amount)
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	if (!Rules || Amount <= 0)
	{
		return 0;
	}
	FIkkiClassProgress& Progress = Saved->Pilot;
	Progress.Xp += Amount;
	int32 Gained = 0;
	while (Progress.Level < Rules->GetMaxLevel() && Progress.Xp >= Rules->GetXpToNext(Progress.Level))
	{
		Progress.Xp -= Rules->GetXpToNext(Progress.Level);
		++Progress.Level;
		++Gained;
	}
	if (Progress.Level >= Rules->GetMaxLevel())
	{
		Progress.Xp = 0;
	}
	Save();
	OnChanged.Broadcast();
	return Gained;
}

int32 UIkkiProgression::GetFreePoints() const
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	int32 Free = Rules ? Rules->GetPointsAtLevel(GetLevel()) : 0;
	for (const int32 Placed : Saved->PilotPoints.Points)
	{
		Free -= Placed;
	}
	return FMath::Max(0, Free);
}

int32 UIkkiProgression::GetStatPoints(EIkkiStat Stat) const
{
	const int32 Index = static_cast<int32>(Stat);
	return Saved->PilotPoints.Points.IsValidIndex(Index) ? Saved->PilotPoints.Points[Index] : 0;
}

bool UIkkiProgression::AddPoint(EIkkiStat Stat)
{
	if (Stat == EIkkiStat::Count || GetFreePoints() <= 0)
	{
		return false;
	}
	++Saved->PilotPoints.Points[static_cast<int32>(Stat)];
	Save();
	OnChanged.Broadcast();
	return true;
}

FIkkiRefundCost UIkkiProgression::GetNextRefundCost() const
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	return Rules ? Rules->GetRefundCost(Saved->PilotPoints.Refunded) : FIkkiRefundCost();
}

UIkkiProgression::ERefundResult UIkkiProgression::RefundPoint(EIkkiStat Stat)
{
	if (GetStatPoints(Stat) <= 0)
	{
		return ERefundResult::NoPoint;
	}
	UIkkiInventory* Inventory = GetGameInstance()->GetSubsystem<UIkkiInventory>();
	const FIkkiRefundCost Cost = GetNextRefundCost();
	if (!Inventory)
	{
		return ERefundResult::CannotPay;
	}
	if (Cost.ItemId.IsNone())
	{
		if (Inventory->GetCredits() < Cost.Quantity)
		{
			return ERefundResult::CannotPay;
		}
		Inventory->AddCredits(-Cost.Quantity);
	}
	else if (!Inventory->RemoveItems(Cost.ItemId, Cost.Quantity))
	{
		return ERefundResult::CannotPay;
	}
	--Saved->PilotPoints.Points[static_cast<int32>(Stat)];
	if (Cost.Quantity > 0)
	{
		++Saved->PilotPoints.Refunded; // Une reprise gratuite ne fait pas monter les prix de plus tard.
	}
	Save();
	OnChanged.Broadcast();
	return ERefundResult::Refunded;
}

void UIkkiProgression::Save() const
{
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Progression);
}
