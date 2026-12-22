#include "UI/Menu/Hub/SIkkiHangarPage.h"

#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgression.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "UI/SIkkiAircraftWindow.h"
#include "Widgets/Layout/SBox.h"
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
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("AVION")))[ MakeClassText(InArgs._Inventory) ]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SIkkiPanel).Title(FText::FromString(TEXT("\u00C9QUIPEMENT")))[ MakeEquipmentList(InArgs._Inventory) ]
				]
			]
			// Centre libre : on y voit le vaisseau qui tourne, ou la fenêtre de l'avion quand elle est ouverte.
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox)
				.Visibility_Lambda([this]() { return bWindowOpen ? EVisibility::Visible : EVisibility::Collapsed; })
				[
					SAssignNew(AircraftWindow, SIkkiAircraftWindow)
					.GameInstance(InArgs._Inventory ? InArgs._Inventory->GetGameInstance() : nullptr)
					.AtHangar(true)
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
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Inventaire (I)"))).OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiHangarPage::ToggleTab, int32(SIkkiAircraftWindow::TabEquipment)))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing, 0.f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Comp\u00E9tences (K)"))).OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiHangarPage::ToggleTab, int32(SIkkiAircraftWindow::TabSkills)))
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
		ToggleTab(SIkkiAircraftWindow::TabEquipment);
		return FReply::Handled();
	}
	if (InKeyEvent.GetKey() == EKeys::K)
	{
		ToggleTab(SIkkiAircraftWindow::TabSkills);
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
		// Niveau de l'avion monté (chaque classe a le sien).
		const UIkkiProgression* Progression = WeakInventory.IsValid() ? WeakInventory->GetGameInstance()->GetSubsystem<UIkkiProgression>() : nullptr;
		const FString LevelText = Class && Progression ? FString::Printf(TEXT("\nNiveau : %d"), Progression->GetLevel(Class)) : FString();
		return FText::FromString(FString::Printf(TEXT("%s%s\nCr\u00E9dits : %d"), *ClassText, *LevelText, Credits));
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
			Ref.Place = EIkkiSlotPlace::Equipment;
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

void SIkkiHangarPage::ToggleTab(int32 Tab)
{
	// Même règle qu'en vol : la touche de l'onglet ouvert ferme, une autre change d'onglet.
	if (bWindowOpen && AircraftWindow->WantsCloseFor(Tab))
	{
		bWindowOpen = false;
		return;
	}
	bWindowOpen = true;
	AircraftWindow->SelectTab(Tab);
}
