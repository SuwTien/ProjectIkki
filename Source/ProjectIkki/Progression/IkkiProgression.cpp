#include "Progression/IkkiProgression.h"

#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Progression/IkkiProgressionRules.h"

namespace
{
	const FString ProgressionSlotName = TEXT("IkkiProgression");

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
	Saved = Cast<UIkkiProgressionSave>(UGameplayStatics::LoadGameFromSlot(ProgressionSlotName, 0));
	if (!Saved)
	{
		Saved = Cast<UIkkiProgressionSave>(UGameplayStatics::CreateSaveGameObject(UIkkiProgressionSave::StaticClass()));
	}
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

void UIkkiProgression::ResetPoints(FName ArmorId)
{
	if (Saved->Allocations.Remove(ArmorId) > 0)
	{
		Save();
		OnChanged.Broadcast();
	}
}

void UIkkiProgression::Save() const
{
	UGameplayStatics::SaveGameToSlot(Saved, ProgressionSlotName, 0);
}
