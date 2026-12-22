#include "UI/Menu/Hub/SIkkiHangarPage.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "UI/Inventory/SIkkiInventoryWindow.h"
#include "UI/Skills/SIkkiSkillWindow.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float SideWidth = 260.f;
}

void SIkkiHangarPage::Construct(const FArguments& InArgs)
{
	HangarInventory = InArgs._Inventory;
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
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("AVION")))[ MakeClassText(InArgs._Inventory) ]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("\u00C9QUIPEMENT")))[ MakeEquipmentList(InArgs._Inventory) ]
				]
			]
			// Centre libre : on y voit le vaisseau qui tourne, ou l'inventaire quand il est ouvert.
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBox)
					.Visibility(this, &SIkkiHangarPage::GetPanelVisibility, ECenterPanel::Inventory)
					[
						SNew(SIkkiInventoryWindow).Inventory(InArgs._Inventory).AtHangar(true)
					]
				]
				+ SOverlay::Slot()
				[
					SAssignNew(SkillsBox, SBox)
					.Visibility(this, &SIkkiHangarPage::GetPanelVisibility, ECenterPanel::Skills)
				]
			]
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
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Inventaire (I)"))).OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiHangarPage::ToggleInventory))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Comp\u00E9tences (K)"))).OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiHangarPage::ToggleSkills))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Atelier"))).OnClicked(InArgs._OnOpenWorkshop)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Vendre"))).OnClicked(InArgs._OnOpenSell)
			]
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

FReply SIkkiHangarPage::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// Même touche qu'en vol (voir UIkkiInputSetup) : ici les menus reçoivent les touches eux-mêmes.
	if (InKeyEvent.GetKey() == EKeys::I)
	{
		ToggleInventory();
		return FReply::Handled();
	}
	if (InKeyEvent.GetKey() == EKeys::K)
	{
		ToggleSkills();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

TSharedRef<SWidget> SIkkiHangarPage::MakeClassText(UIkkiInventory* Inventory) const
{
	// La classe vient de l'armure montée : on la change en glissant une autre armure dans sa case (inventaire).
	const TWeakObjectPtr<UIkkiInventory> WeakInventory = Inventory;
	auto GetClassText = [WeakInventory]()
	{
		const TCHAR Class = WeakInventory.IsValid() ? WeakInventory->GetAircraftClass() : 0;
		const FString ClassText = Class ? FString::Printf(TEXT("Classe : %s"), *IkkiAircraftClass::GetName(Class)) : FString(TEXT("Aucune armure"));
		const int32 Credits = WeakInventory.IsValid() ? WeakInventory->GetCredits() : 0;
		return FText::FromString(FString::Printf(TEXT("%s\nCr\u00E9dits : %d"), *ClassText, Credits));
	};
	return SNew(SBox).WidthOverride(SideWidth)
		[
			SNew(STextBlock).Text_Lambda(GetClassText).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
		];
}

TSharedRef<SWidget> SIkkiHangarPage::MakeEquipmentList(UIkkiInventory* Inventory) const
{
	// L'équipement monté, lu dans l'inventaire (on le change dans la fenêtre d'inventaire, touche I en vol).
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TWeakObjectPtr<UIkkiInventory> WeakInventory = Inventory;
	for (int32 Type = 0; Type < IkkiEquipmentSlotCount; ++Type)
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

void SIkkiHangarPage::ToggleSkills()
{
	TogglePanel(ECenterPanel::Skills);
	// Refaite à chaque ouverture : la classe a pu changer avec l'armure.
	if (OpenPanel == ECenterPanel::Skills && SkillsBox.IsValid())
	{
		SkillsBox->SetContent(SNew(SIkkiSkillWindow).GameInstance(HangarInventory.IsValid() ? HangarInventory->GetGameInstance() : nullptr).AtHangar(true));
	}
}
