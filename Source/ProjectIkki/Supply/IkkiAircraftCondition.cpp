#include "Supply/IkkiAircraftCondition.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Supply/IkkiAircraftConditionSave.h"
#include "Supply/IkkiSupplyRules.h"

namespace
{
	/** Au-dessus de cette part, c'est plein : on ne propose pas de racheter trois balles. */
	constexpr float ConditionFullRatio = 0.995f;
}

void UIkkiAircraftCondition::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiSupplyRules>();
	Collection.InitializeDependency<UIkkiInventory>();
	Collection.InitializeDependency<UIkkiCharacterRoster>();
	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiAircraftCondition::Load);
}

void UIkkiAircraftCondition::Load()
{
	Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadOrCreateSave<UIkkiAircraftConditionSave>(IkkiCharacterSaves::Condition);
	while (Saved->Ratios.Num() < IkkiSupplyCount)
	{
		Saved->Ratios.Add(1.f);
	}
}

void UIkkiAircraftCondition::Save() const
{
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::Condition);
}

float UIkkiAircraftCondition::GetRatio(EIkkiSupply Supply) const
{
	return Saved->Ratios[static_cast<int32>(Supply)];
}

void UIkkiAircraftCondition::SetRatio(EIkkiSupply Supply, float Ratio)
{
	Saved->Ratios[static_cast<int32>(Supply)] = FMath::Clamp(Ratio, 0.f, 1.f);
}

bool UIkkiAircraftCondition::IsFull(EIkkiSupply Supply) const
{
	return GetRatio(Supply) >= ConditionFullRatio;
}

bool UIkkiAircraftCondition::NeedsSupply() const
{
	for (int32 Index = 0; Index < IkkiSupplyCount; ++Index)
	{
		if (!IsFull(static_cast<EIkkiSupply>(Index)))
		{
			return true;
		}
	}
	return false;
}

int32 UIkkiAircraftCondition::GetPrice(EIkkiSupply Supply) const
{
	if (IsFull(Supply))
	{
		return 0;
	}
	const FString Classes = GetGameInstance()->GetSubsystem<UIkkiInventory>()->GetAircraftClasses();
	const FIkkiSupplyRule Rule = GetGameInstance()->GetSubsystem<UIkkiSupplyRules>()->Get(Supply, Classes);
	return FMath::CeilToInt((1.f - GetRatio(Supply)) * Rule.FullPrice);
}

int32 UIkkiAircraftCondition::GetTotalPrice() const
{
	int32 Total = 0;
	for (int32 Index = 0; Index < IkkiSupplyCount; ++Index)
	{
		Total += GetPrice(static_cast<EIkkiSupply>(Index));
	}
	return Total;
}

UIkkiAircraftCondition::EBuyResult UIkkiAircraftCondition::Fill(EIkkiSupply Supply)
{
	UIkkiInventory* Inventory = GetGameInstance()->GetSubsystem<UIkkiInventory>();
	const int32 Price = GetPrice(Supply);
	const int32 Paid = FMath::Min(Price, Inventory->GetCredits());
	if (Price > 0 && Paid <= 0)
	{
		return EBuyResult::NoCredits;
	}
	if (Paid > 0)
	{
		Inventory->AddCredits(-Paid);
	}
	if (Paid < Price)
	{
		const float Ratio = GetRatio(Supply);
		SetRatio(Supply, Ratio + (1.f - Ratio) * Paid / Price);
		return EBuyResult::PartlyFilled;
	}
	SetRatio(Supply, 1.f);
	return EBuyResult::Filled;
}

UIkkiAircraftCondition::EBuyResult UIkkiAircraftCondition::Buy(EIkkiSupply Supply)
{
	const EBuyResult Result = Fill(Supply);
	Save();
	OnBought.Broadcast();
	return Result;
}

UIkkiAircraftCondition::EBuyResult UIkkiAircraftCondition::BuyAll()
{
	bool bBoughtSome = false;
	bool bMissing = false;
	for (int32 Index = 0; Index < IkkiSupplyCount; ++Index)
	{
		const EIkkiSupply Supply = static_cast<EIkkiSupply>(Index);
		if (!IsFull(Supply))
		{
			const EBuyResult Result = Fill(Supply);
			bBoughtSome |= Result != EBuyResult::NoCredits;
			bMissing |= Result != EBuyResult::Filled;
		}
	}
	Save();
	OnBought.Broadcast();
	if (!bMissing)
	{
		return EBuyResult::Filled;
	}
	return bBoughtSome ? EBuyResult::PartlyFilled : EBuyResult::NoCredits;
}
