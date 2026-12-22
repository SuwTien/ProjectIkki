#include "UI/Kit/SIkkiTabs.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"

namespace
{
	constexpr float TabWidth = 200.f;
}

void SIkkiTabs::Construct(const FArguments& InArgs)
{
	OnTabSelected = InArgs._OnTabSelected;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing * 2.f)
		[
			SAssignNew(TabBar, SHorizontalBox)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SAssignNew(Pages, SWidgetSwitcher)
		]
	];
}

void SIkkiTabs::AddTab(const FText& Label, const TSharedRef<SWidget>& Content)
{
	const int32 Index = TabCount++;
	TabBar->AddSlot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
	[
		SNew(SIkkiButton)
		.Text(Label)
		.Width(TabWidth)
		.IsSelected(this, &SIkkiTabs::IsActive, Index)
		.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiTabs::Select, Index))
	];
	Pages->AddSlot()[ Content ];
}

void SIkkiTabs::Select(int32 Index)
{
	Pages->SetActiveWidgetIndex(Index);
	OnTabSelected.ExecuteIfBound(Index);
}

int32 SIkkiTabs::GetActiveIndex() const
{
	return Pages->GetActiveWidgetIndex();
}

bool SIkkiTabs::IsActive(int32 Index) const
{
	return GetActiveIndex() == Index;
}
