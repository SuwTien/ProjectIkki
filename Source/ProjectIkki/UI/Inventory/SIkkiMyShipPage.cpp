#include "UI/Inventory/SIkkiMyShipPage.h"

#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiStatBreakdown.h"
#include "Progression/IkkiProgression.h"
#include "Skills/IkkiSkillComponent.h"
#include "UI/Inventory/SIkkiPartCard.h"
#include "UI/Inventory/SIkkiShipStage.h"
#include "UI/Inventory/SIkkiSlotGrid.h"
#include "UI/Inventory/SIkkiStatBreakdownView.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Le sac s'étale sur toute la largeur, sous l'avion. */
	constexpr int32 MyShipBagColumns = 15;
	constexpr float MyShipStatsWidth = 540.f;
	constexpr float MyShipFilterWidth = 150.f;
	constexpr float MyShipBuffCheckInterval = 0.25f;
}

void SIkkiMyShipPage::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	bCanEquip = InArgs._CanEquip;
	Inventory = InArgs._GameInstance ? InArgs._GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	if (!Inventory.IsValid())
	{
		return;
	}
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ MakePartColumn(EIkkiItemType::Engine, EIkkiItemType::Missile) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Fill)[ SNew(SIkkiShipStage).GameInstance(InArgs._GameInstance) ]
				+ SHorizontalBox::Slot().AutoWidth()[ MakePartColumn(EIkkiItemType::Cannon, EIkkiItemType::Electronics) ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing)[ MakeBagHeader() ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SIkkiSlotGrid).Inventory(Inventory.Get()).Columns(MyShipBagColumns).Count(UIkkiInventory::BagSize).CanEquip(bCanEquip)
				.IsShown([this](const FIkkiItemDefinition& Item) { return PassesFilter(Item); })
				.OnHovered(FIkkiOnSlotHovered::CreateSP(this, &SIkkiMyShipPage::HandleSlotHovered))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::PanelPadding * 0.75f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(MyShipStatsWidth)[ SAssignNew(StatsView, SIkkiStatBreakdownView) ]
		]
	];

	Inventory->OnChanged.AddSP(this, &SIkkiMyShipPage::RefreshStats);
	if (UIkkiProgression* Progression = InArgs._GameInstance->GetSubsystem<UIkkiProgression>())
	{
		Progression->OnChanged.AddSP(this, &SIkkiMyShipPage::RefreshStats);
	}
	RefreshStats();
	RegisterActiveTimer(MyShipBuffCheckInterval, FWidgetActiveTimerDelegate::CreateSP(this, &SIkkiMyShipPage::WatchBuffs));
}

EActiveTimerReturnType SIkkiMyShipPage::WatchBuffs(double CurrentTime, float DeltaTime)
{
	TArray<FName> Running;
	if (GameInstance.IsValid())
	{
		for (const FIkkiActiveBuff& Buff : UIkkiSkillComponent::GetLocalRunningBuffs(*GameInstance))
		{
			Running.Add(Buff.SkillId);
		}
	}
	if (Running != ShownBuffs)
	{
		ShownBuffs = Running;
		RefreshStats();
	}
	return EActiveTimerReturnType::Continue;
}

TSharedRef<SWidget> SIkkiMyShipPage::MakePartColumn(EIkkiItemType Top, EIkkiItemType Bottom)
{
	auto MakeCard = [this](EIkkiItemType Type)
	{
		return SNew(SIkkiPartCard).Inventory(Inventory.Get()).Type(Type).CanEquip(bCanEquip).IsHighlighted(this, &SIkkiMyShipPage::IsHoveredFor, Type);
	};
	return SNew(SBox).HeightOverride(SIkkiShipStage::Height)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Top)[ MakeCard(Top) ]
			+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Bottom)[ MakeCard(Bottom) ]
		];
}

TSharedRef<SWidget> SIkkiMyShipPage::MakeBagHeader()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, IkkiUiStyle::Spacing * 2.f, 0.f)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("Mon sac"))).Font(IkkiUiStyle::HeadingFont()).ColorAndOpacity(IkkiUiStyle::Accent())
		]
		+ SHorizontalBox::Slot().AutoWidth()[ MakeFilterButton(TEXT("Tout"), EBagFilter::All) ]
		+ SHorizontalBox::Slot().AutoWidth()[ MakeFilterButton(TEXT("Pi\u00E8ces"), EBagFilter::Parts) ]
		+ SHorizontalBox::Slot().AutoWidth()[ MakeFilterButton(TEXT("Mat\u00E9riaux"), EBagFilter::Materials) ]
		+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(this, &SIkkiMyShipPage::DescribeBag).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
		];
}

TSharedRef<SWidget> SIkkiMyShipPage::MakeFilterButton(const TCHAR* Label, EBagFilter Value)
{
	return SNew(SBox).Padding(FMargin(0.f, 0.f, IkkiUiStyle::Spacing, 0.f))
		[
			SNew(SIkkiButton).Text(FText::FromString(Label)).Width(MyShipFilterWidth)
			.IsSelected_Lambda([this, Value]() { return Filter == Value; })
			.OnClicked(FSimpleDelegate::CreateSPLambda(this, [this, Value]() { Filter = Value; }))
		];
}

bool SIkkiMyShipPage::PassesFilter(const FIkkiItemDefinition& Item) const
{
	return Filter == EBagFilter::All || (Item.Type == EIkkiItemType::Material) == (Filter == EBagFilter::Materials);
}

FText SIkkiMyShipPage::DescribeBag() const
{
	if (!Inventory.IsValid())
	{
		return FText::GetEmpty();
	}
	int32 Used = 0;
	for (int32 Index = 0; Index < UIkkiInventory::BagSize; ++Index)
	{
		Used += Inventory->GetItem({ EIkkiSlotPlace::Bag, Index }) ? 1 : 0;
	}
	return FText::FromString(FString::Printf(TEXT("%d / %d     %d cr\u00E9dits"), Used, UIkkiInventory::BagSize, Inventory->GetCredits()));
}

void SIkkiMyShipPage::HandleSlotHovered(const FIkkiSlotRef& Slot, bool bHovered)
{
	if (bHovered)
	{
		HoveredSlot = Slot;
	}
	else if (HoveredSlot.IsSet() && HoveredSlot.GetValue() == Slot)
	{
		HoveredSlot.Reset();
	}
	RefreshStats();
}

const FIkkiItemDefinition* SIkkiMyShipPage::GetHoveredPart() const
{
	const FIkkiItemDefinition* Item = Inventory.IsValid() && HoveredSlot.IsSet() ? Inventory->GetItem(HoveredSlot.GetValue()) : nullptr;
	return Item && Item->Type < EIkkiItemType::Material && Item->Type != EIkkiItemType::Ship ? Item : nullptr;
}

bool SIkkiMyShipPage::IsHoveredFor(EIkkiItemType Type) const
{
	const FIkkiItemDefinition* Part = GetHoveredPart();
	return Part && Part->Type == Type && Inventory->FitsAircraft(*Part);
}

void SIkkiMyShipPage::RefreshStats()
{
	if (!Inventory.IsValid() || !GameInstance.IsValid())
	{
		return;
	}
	FString Caption = bCanEquip ? TEXT("Tout s'additionne : l'avion, tes points, tes pi\u00E8ces et tes buffs en cours")
		: TEXT("En vol, on ne change pas ses pi\u00E8ces : pose-toi sur un pad ou reviens en ville");
	TArray<FIkkiItemInstance> Equipped = Inventory->GetEquippedItems();
	const TArray<FIkkiStatLine> Current = IkkiStatBreakdown::Make(*GameInstance, Equipped);
	TArray<FIkkiStatLine> Preview;
	if (const FIkkiItemDefinition* Part = GetHoveredPart())
	{
		const FIkkiItemInstance Hovered = Inventory->GetInstance(HoveredSlot.GetValue());
		const FString Name = IkkiItemBonusMath::MakeName(GameInstance.Get(), *Part, Hovered.Bonuses);
		if (Inventory->FitsAircraft(*Part))
		{
			Caption = FString::Printf(TEXT("Si tu montes : %s (%s)"), *Name, bCanEquip ? TEXT("double-clic") : TEXT("en ville ou sur un pad"));
			Equipped[static_cast<int32>(Part->Type)] = Hovered;
			Preview = IkkiStatBreakdown::Make(*GameInstance, Equipped);
		}
		else
		{
			Caption = FString::Printf(TEXT("%s : pas pour ton avion"), *Name);
		}
	}
	StatsView->Show(Caption, Current, Preview);
}
