#include "UI/Menu/Hub/SIkkiHangarPage.h"

#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Emplacements d'équipement et ce qui y est monté. Provisoire : viendra des pièces de l'avion (Data Assets). */
	struct FIkkiSlotRow
	{
		const TCHAR* Slot;
		const TCHAR* Part;
	};
	const FIkkiSlotRow EquipmentSlots[] = {
		{ TEXT("Arme principale"), TEXT("Canon standard") },
		{ TEXT("Arme secondaire"), TEXT("Missile standard") },
		{ TEXT("Moteur"), TEXT("Moteur de s\u00E9rie") },
		{ TEXT("Blindage"), TEXT("Coque de s\u00E9rie") },
		{ TEXT("\u00C9lectronique"), TEXT("- vide -") },
	};

	const TCHAR* const Shops[] = { TEXT("Armes"), TEXT("Moteurs"), TEXT("Blindages"), TEXT("\u00C9lectronique"), TEXT("Pi\u00E8ces d\u00E9tach\u00E9es") };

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
				SNew(SIkkiPanel).Title(FText::FromString(TEXT("\u00C9QUIPEMENT")))[ MakeEquipmentList() ]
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

TSharedRef<SWidget> SIkkiHangarPage::MakeEquipmentList() const
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const FIkkiSlotRow& Row : EquipmentSlots)
	{
		List->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(Row.Slot)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(Row.Part)).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
		];
	}
	return List;
}

TSharedRef<SWidget> SIkkiHangarPage::MakeShopList(const FIkkiOnOpenShop& OnOpenShop) const
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const TCHAR* Shop : Shops)
	{
		const FText Name = FText::FromString(Shop);
		List->AddSlot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
		[
			SNew(SIkkiButton)
			.Text(Name)
			.Width(SideWidth)
			.OnClicked(FSimpleDelegate::CreateLambda([OnOpenShop, Name]() { OnOpenShop.ExecuteIfBound(Name); }))
		];
	}
	return List;
}
