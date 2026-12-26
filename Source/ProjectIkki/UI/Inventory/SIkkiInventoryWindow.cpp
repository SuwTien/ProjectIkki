#include "UI/Inventory/SIkkiInventoryWindow.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Inventory/SIkkiSlotGrid.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiInventoryWindow::Construct(const FArguments& InArgs)
{
	bArmorChange = InArgs._ArmorChange;
	bAllowSell = InArgs._AllowSell;
	TSharedRef<SWidget> Content = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, IkkiUiStyle::PanelPadding, 0.f)[ MakeEquipment(InArgs._Inventory) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SIkkiSlotGrid).Inventory(InArgs._Inventory).Columns(UIkkiInventory::BagColumns).Count(UIkkiInventory::BagSize)
				.ArmorChange(bArmorChange).AllowSell(bAllowSell)
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakInventory = TWeakObjectPtr<UIkkiInventory>(InArgs._Inventory)]()
			{
				return FText::FromString(FString::Printf(TEXT("Cr\u00E9dits : %d"), WeakInventory.IsValid() ? WeakInventory->GetCredits() : 0));
			})
			.Font(IkkiUiStyle::ButtonFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(bAllowSell
				? TEXT("Clic droit sur un objet du sac : le vendre (moiti\u00E9 prix)")
				: bArmorChange
					? TEXT("Glisser un objet pour le d\u00E9placer ou l'\u00E9quiper. Armure : glisser la nouvelle sur l'ancienne")
					: TEXT("Glisser un objet pour le d\u00E9placer ou l'\u00E9quiper. L'armure se change en ville, pas en vol")))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::TextDim())
		];
	if (InArgs._Framed)
	{
		ChildSlot[ SNew(SIkkiPanel).Title(FText::FromString(TEXT("INVENTAIRE")))[ Content ] ];
	}
	else
	{
		ChildSlot[ Content ];
	}
}

TSharedRef<SWidget> SIkkiInventoryWindow::MakeEquipment(UIkkiInventory* Inventory) const
{
	TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	for (int32 Index = 0; Index < IkkiEquipmentSlotCount; ++Index)
	{
		FIkkiSlotRef Ref;
		Ref.Place = EIkkiSlotPlace::Equipment;
		Ref.Index = Index;
		Column->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ SNew(SIkkiItemSlot).Inventory(Inventory).SlotRef(Ref).ArmorChange(bArmorChange).AllowSell(bAllowSell) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(UIkkiItemCatalog::GetTypeName(static_cast<EIkkiItemType>(Index))))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
			]
		];
	}
	return Column;
}
