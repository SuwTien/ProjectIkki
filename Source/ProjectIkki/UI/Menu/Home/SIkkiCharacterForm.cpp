#include "UI/Menu/Home/SIkkiCharacterForm.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Characters/IkkiLookCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiCharacterForm::Construct(const FArguments& InArgs)
{
	Roster = InArgs._Roster;
	OnLookPicked = InArgs._OnLookPicked;
	OnCreated = InArgs._OnCreated;
	if (InArgs._Looks && InArgs._Looks->GetAll().Num() > 0)
	{
		PickedLook = InArgs._Looks->GetAll()[0].Id;
	}

	auto Label = [](const TCHAR* Text) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::TextDim());
	};

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("NOUVEAU PERSONNAGE")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Label(TEXT("Nom")) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
			[
				SNew(SBox)
				.WidthOverride(IkkiUiStyle::ButtonWidth)
				[
					SAssignNew(NameBox, SEditableTextBox).Font(IkkiUiStyle::ButtonFont())
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(this, &SIkkiCharacterForm::GetNameError).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Accent())
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, IkkiUiStyle::Spacing * 0.5f)[ Label(TEXT("Personnage")) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).MaxDesiredHeight(360.f)[ MakeLookList(InArgs._Looks) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, IkkiUiStyle::Spacing)
			[
				Label(TEXT("Ce choix est d\u00E9finitif."))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Cr\u00E9er")))
				.IsEnabled(this, &SIkkiCharacterForm::CanCreate)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiCharacterForm::Create))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 0.5f)
			[
				SNew(SIkkiButton).Text(FText::FromString(TEXT("Annuler"))).OnClicked(InArgs._OnCancel)
			]
		]
	];
}

TSharedRef<SWidget> SIkkiCharacterForm::MakeLookList(const UIkkiLookCatalog* Looks)
{
	TSharedRef<SScrollBox> List = SNew(SScrollBox);
	if (Looks)
	{
		for (const FIkkiCharacterLook& Look : Looks->GetAll())
		{
			List->AddSlot().Padding(0.f, IkkiUiStyle::Spacing * 0.25f)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(Look.Name))
				.IsSelected(this, &SIkkiCharacterForm::IsPicked, Look.Id)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiCharacterForm::PickLook, Look.Id))
			];
		}
	}
	return List;
}

void SIkkiCharacterForm::PickLook(FName LookId)
{
	PickedLook = LookId;
	OnLookPicked.ExecuteIfBound(LookId);
}

FText SIkkiCharacterForm::GetNameError() const
{
	return Roster.IsValid() && NameBox.IsValid() ? Roster->GetNameError(NameBox->GetText().ToString()) : FText::GetEmpty();
}

bool SIkkiCharacterForm::CanCreate() const
{
	return Roster.IsValid() && !PickedLook.IsNone() && GetNameError().IsEmpty();
}

void SIkkiCharacterForm::Create()
{
	if (Roster.IsValid() && Roster->Create(NameBox->GetText().ToString(), PickedLook))
	{
		OnCreated.ExecuteIfBound();
	}
}
