#include "UI/Town/SIkkiChestPage.h"

#include "Inventory/IkkiChest.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Inventory/SIkkiSlotGrid.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TSharedRef<SWidget> MakeChestText(const TCHAR* Text, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(Color);
	}

	TSharedRef<SWidget> MakeChestSide(UIkkiInventory* Inventory, const TCHAR* Title, EIkkiSlotPlace Place, int32 Columns, int32 Count)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
			[
				MakeChestText(Title, IkkiUiStyle::Text())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SIkkiSlotGrid).Inventory(Inventory).Place(Place).Columns(Columns).Count(Count).ChestOpen(true)
			];
	}
}

void SIkkiChestPage::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)
			[
				MakeChestSide(InArgs._Inventory, TEXT("Coffre (tous tes personnages)"), EIkkiSlotPlace::Chest, UIkkiChest::Columns, UIkkiChest::Size)
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MakeChestSide(InArgs._Inventory, TEXT("Sac de ce personnage"), EIkkiSlotPlace::Bag, UIkkiInventory::BagColumns, UIkkiInventory::BagSize)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			MakeChestText(TEXT("Double-clic ou glisser : passer un objet du sac au coffre, ou l'inverse"), IkkiUiStyle::TextDim())
		]
	];
}
