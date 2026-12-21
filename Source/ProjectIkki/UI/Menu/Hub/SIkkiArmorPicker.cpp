#include "UI/Menu/Hub/SIkkiArmorPicker.h"

#include "Inventory/IkkiInventory.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiArmorPicker::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	Width = InArgs._Width;

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ SAssignNew(ArmorList, SVerticalBox) ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 0.5f, 0.f, 0.f)
		[
			SNew(STextBlock).Text(this, &SIkkiArmorPicker::GetClassText).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
		]
	];

	if (UIkkiInventory* Owner = Inventory.Get())
	{
		ChangedHandle = Owner->OnChanged.AddSP(this, &SIkkiArmorPicker::Rebuild);
	}
	Rebuild();
}

SIkkiArmorPicker::~SIkkiArmorPicker()
{
	if (UIkkiInventory* Owner = Inventory.Get())
	{
		Owner->OnChanged.Remove(ChangedHandle);
	}
}

void SIkkiArmorPicker::Rebuild()
{
	ArmorList->ClearChildren();
	UIkkiInventory* Owner = Inventory.Get();
	if (!Owner)
	{
		return;
	}

	const TWeakObjectPtr<UIkkiInventory> WeakInventory = Inventory;
	const TArray<const FIkkiItemDefinition*> Armors = Owner->GetOwnedArmors();
	for (int32 Index = 0; Index < Armors.Num(); ++Index)
	{
		const FName ArmorId = Armors[Index]->Id;
		ArmorList->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(Armors[Index]->Name))
			.Width(Width)
			.IsSelected_Lambda([WeakInventory, ArmorId]()
			{
				return WeakInventory.IsValid() && WeakInventory->GetEquippedIds()[static_cast<int32>(EIkkiItemType::Armor)] == ArmorId;
			})
			.OnClicked(FSimpleDelegate::CreateLambda([WeakInventory, ArmorId]()
			{
				if (WeakInventory.IsValid())
				{
					WeakInventory->EquipArmor(ArmorId);
				}
			}))
		];
	}
}

FText SIkkiArmorPicker::GetClassText() const
{
	const UIkkiInventory* Owner = Inventory.Get();
	const TCHAR Class = Owner ? Owner->GetAircraftClass() : 0;
	return FText::FromString(Class ? FString::Printf(TEXT("Classe : %s"), *IkkiAircraftClass::GetName(Class)) : FString(TEXT("Aucune armure")));
}
