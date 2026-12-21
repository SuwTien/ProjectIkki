#include "UI/Menu/Hub/SIkkiHangarPage.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float SideWidth = 260.f;
}

void SIkkiHangarPage::Construct(const FArguments& InArgs)
{
	ChildSlot
	.Padding(IkkiUiStyle::PanelPadding)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
				[
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("AVION")))[ MakeClassPicker(InArgs._Inventory) ]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("\u00C9QUIPEMENT")))[ MakeEquipmentList(InArgs._Inventory) ]
				]
			]
			// Centre libre : on y voit le vaisseau qui tourne.
			+ SHorizontalBox::Slot().FillWidth(1.f)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SIkkiPanel).Title(FText::FromString(TEXT("BOUTIQUES")))[ MakeShopList(InArgs._OnOpenShop) ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("D\u00E9coller"))).OnClicked(InArgs._OnLaunch)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Retour"))).OnClicked(InArgs._OnBack)
			]
		]
	];
}

TSharedRef<SWidget> SIkkiHangarPage::MakeClassPicker(UIkkiInventory* Inventory) const
{
	// Une lettre par classe ; la classe choisie est en couleur pleine. Les objets des autres classes ne se montent pas.
	const TWeakObjectPtr<UIkkiInventory> WeakInventory = Inventory;
	TSharedRef<SHorizontalBox> Letters = SNew(SHorizontalBox);
	for (const TCHAR Class : IkkiAircraftClass::All)
	{
		Letters->AddSlot().AutoWidth().Padding(2.f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(FString::Chr(Class)))
			.Width(SideWidth / 4.f - 4.f)
			.IsSelected_Lambda([WeakInventory, Class]() { return WeakInventory.IsValid() && WeakInventory->GetAircraftClass() == Class; })
			.OnClicked(FSimpleDelegate::CreateLambda([WeakInventory, Class]()
			{
				if (WeakInventory.IsValid())
				{
					WeakInventory->SetAircraftClass(Class);
				}
			}))
		];
	}
	auto GetClassName = [WeakInventory]()
	{
		return FText::FromString(WeakInventory.IsValid() ? IkkiAircraftClass::GetName(WeakInventory->GetAircraftClass()) : FString());
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Letters ]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing * 0.5f, 0.f, 0.f)
		[
			SNew(STextBlock).Text_Lambda(GetClassName).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
		];
}

TSharedRef<SWidget> SIkkiHangarPage::MakeEquipmentList(UIkkiInventory* Inventory) const
{
	// L'équipement monté, lu dans l'inventaire (on le change dans la fenêtre d'inventaire, touche I en vol).
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TWeakObjectPtr<UIkkiInventory> WeakInventory = Inventory;
	for (int32 Type = 0; Type < static_cast<int32>(EIkkiItemType::Count); ++Type)
	{
		auto GetPartName = [WeakInventory, Type]()
		{
			FIkkiSlotRef Ref;
			Ref.bEquipment = true;
			Ref.Index = Type;
			const FIkkiItemDefinition* Item = WeakInventory.IsValid() ? WeakInventory->GetItem(Ref) : nullptr;
			return FText::FromString(Item ? Item->Name : FString(TEXT("- vide -")));
		};
		List->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(UIkkiItemCatalog::GetTypeName(static_cast<EIkkiItemType>(Type))))
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text_Lambda(GetPartName).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
		];
	}
	return List;
}

TSharedRef<SWidget> SIkkiHangarPage::MakeShopList(const FIkkiOnOpenShop& OnOpenShop) const
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	// Une boutique par type d'objet : elle vend les objets de la liste de ce type.
	for (int32 Type = 0; Type < static_cast<int32>(EIkkiItemType::Count); ++Type)
	{
		List->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(UIkkiItemCatalog::GetTypeName(static_cast<EIkkiItemType>(Type))))
			.Width(SideWidth)
			.OnClicked(FSimpleDelegate::CreateLambda([OnOpenShop, Type]() { OnOpenShop.ExecuteIfBound(Type); }))
		];
	}
	return List;
}
