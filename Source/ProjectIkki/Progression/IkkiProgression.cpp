#include "Progression/IkkiProgression.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	int32 SumAllocatedPoints(const TArray<int32>& Points)
	{
		int32 Total = 0;
		for (const int32 Value : Points)
		{
			Total += Value;
		}
		return Total;
	}
}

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
}

void UIkkiProgression::Reload()
{
	Load();
	OnChanged.Broadcast();
}

const FIkkiClassProgress* UIkkiProgression::FindClass(TCHAR Class) const
{
	return Saved->Classes.Find(FString::Chr(Class));
}

int32 UIkkiProgression::GetLevel(TCHAR Class) const
{
	const FIkkiClassProgress* Progress = FindClass(Class);
	return Progress ? Progress->Level : 1;
}

int32 UIkkiProgression::GetXp(TCHAR Class) const
{
	const FIkkiClassProgress* Progress = FindClass(Class);
	return Progress ? Progress->Xp : 0;
}

int32 UIkkiProgression::AddXp(TCHAR Class, int32 Amount)
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	if (!Rules || Amount <= 0 || !IkkiAircraftClass::IsValid(Class))
	{
		return 0;
	}
	FIkkiClassProgress& Progress = Saved->Classes.FindOrAdd(FString::Chr(Class));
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

const FIkkiStatAllocation* UIkkiProgression::FindAllocation(FName ArmorId) const
{
	return Saved->Allocations.Find(ArmorId);
}

FIkkiStatAllocation& UIkkiProgression::GetAllocation(FName ArmorId)
{
	FIkkiStatAllocation& Allocation = Saved->Allocations.FindOrAdd(ArmorId);
	Allocation.Points.SetNumZeroed(IkkiStatCount);
	return Allocation;
}

int32 UIkkiProgression::GetFreePoints(FName ArmorId, TCHAR Class) const
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	const FIkkiStatAllocation* Allocation = FindAllocation(ArmorId);
	const int32 Earned = Rules ? Rules->GetPointsAtLevel(GetLevel(Class)) : 0;
	return FMath::Max(0, Earned - (Allocation ? SumAllocatedPoints(Allocation->Points) : 0));
}

int32 UIkkiProgression::GetStatPoints(FName ArmorId, EIkkiStat Stat) const
{
	const FIkkiStatAllocation* Allocation = FindAllocation(ArmorId);
	const int32 Index = static_cast<int32>(Stat);
	return Allocation && Allocation->Points.IsValidIndex(Index) ? Allocation->Points[Index] : 0;
}

bool UIkkiProgression::AddPoint(FName ArmorId, TCHAR Class, EIkkiStat Stat)
{
	if (ArmorId.IsNone() || Stat == EIkkiStat::Count || GetFreePoints(ArmorId, Class) <= 0)
	{
		return false;
	}
	++GetAllocation(ArmorId).Points[static_cast<int32>(Stat)];
	Save();
	OnChanged.Broadcast();
	return true;
}

FIkkiRefundCost UIkkiProgression::GetNextRefundCost(FName ArmorId) const
{
	const UIkkiProgressionRules* Rules = GetGameInstance()->GetSubsystem<UIkkiProgressionRules>();
	const FIkkiStatAllocation* Allocation = FindAllocation(ArmorId);
	return Rules ? Rules->GetRefundCost(Allocation ? Allocation->Refunded : 0) : FIkkiRefundCost();
}

UIkkiProgression::ERefundResult UIkkiProgression::RefundPoint(FName ArmorId, EIkkiStat Stat)
{
	if (GetStatPoints(ArmorId, Stat) <= 0)
	{
		return ERefundResult::NoPoint;
	}
	UIkkiInventory* Inventory = GetGameInstance()->GetSubsystem<UIkkiInventory>();
	const FIkkiRefundCost Cost = GetNextRefundCost(ArmorId);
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
	FIkkiStatAllocation& Allocation = GetAllocation(ArmorId);
	--Allocation.Points[static_cast<int32>(Stat)];
	++Allocation.Refunded;
	Save();
	OnChanged.Broadcast();
	return ERefundResult::Refunded;
}

void UIkkiProgression::Save() const
{
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Progression);
}
