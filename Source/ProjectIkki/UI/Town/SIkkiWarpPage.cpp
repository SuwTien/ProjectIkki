#include "UI/Town/SIkkiWarpPage.h"

#include "Engine/GameInstance.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "World/IkkiZoneCatalog.h"
#include "World/IkkiZoneUnlocks.h"

namespace
{
	constexpr float WarpListMaxHeight = 400.f;

	TSharedRef<SWidget> MakeWarpText(const FString& Text)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim());
	}

	TSharedRef<SWidget> MakeLockedZone(const FString& Name)
	{
		return SNew(SBox).HeightOverride(IkkiUiStyle::ButtonHeight).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				MakeWarpText(Name + TEXT(" (verrouill\u00E9e)"))
			];
	}
}

void SIkkiWarpPage::Construct(const FArguments& InArgs)
{
	const UIkkiZoneUnlocks* Unlocks = InArgs._GameInstance->GetSubsystem<UIkkiZoneUnlocks>();
	const TSharedRef<SScrollBox> List = SNew(SScrollBox);
	TArray<int32> Zones;
	for (int32 Zone = 0; Zone < IkkiZones::GetCount(); ++Zone)
	{
		Zones.Add(Zone);
	}
	Zones.StableSort([](int32 A, int32 B) { return IkkiZones::Get(A).Order < IkkiZones::Get(B).Order; });
	for (const int32 Zone : Zones)
	{
		const FIkkiZoneSettings& Settings = IkkiZones::Get(Zone);
		if (!Settings.bReachableFromTown)
		{
			continue;
		}
		TSharedRef<SWidget> Row = MakeLockedZone(Settings.Name);
		if (Unlocks->IsUnlocked(Zone))
		{
			Row = SNew(SIkkiButton)
				.Text(FText::FromString(Settings.Name))
				.OnClicked(FSimpleDelegate::CreateLambda([OnChosen = InArgs._OnChosen, Zone]() { OnChosen.ExecuteIfBound(Zone); }));
		}
		List->AddSlot().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 0.5f)[ Row ];
	}

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
		[
			MakeWarpText(TEXT("Clique sur une map pour y aller"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).MaxDesiredHeight(WarpListMaxHeight)[ List ]
		]
	];
}
