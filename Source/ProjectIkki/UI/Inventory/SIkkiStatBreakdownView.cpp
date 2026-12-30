#include "UI/Inventory/SIkkiStatBreakdownView.h"

#include "Core/IkkiNumberText.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float BreakdownTotalWidth = 92.f;
	constexpr float BreakdownColumnWidth = 60.f;
	constexpr float BreakdownBarHeight = 4.f;
	/** Écart trop petit pour être affiché (un chiffre après la virgule). */
	constexpr float BreakdownMinChange = 0.05f;

	TSharedRef<SWidget> MakeBreakdownCell(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color, float Width)
	{
		return SNew(SBox).WidthOverride(Width).HAlign(HAlign_Right).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color)
			];
	}

	/** Une part de cette stat : rien si elle est nulle ; signée, sauf celle de l'avion. */
	FString DescribeBreakdownPart(const FIkkiStatLine& Line, float Value, bool bSigned)
	{
		if (FMath::Abs(Value) < BreakdownMinChange)
		{
			return FString();
		}
		const float Shown = Value * Line.ShownSign;
		return IkkiNumberText::WithPercent(bSigned ? IkkiNumberText::MakeSigned(Shown) : IkkiNumberText::Make(Shown), Line.Unit);
	}

	/** Une ligne : nom, écart, total, puis avion, pilote, pièces et buffs. Sert aussi à l'en-tête. */
	TSharedRef<SWidget> MakeBreakdownLine(const FString& Name, const FString& Change, const FLinearColor& ChangeColor, const FString& Total,
		const FString& Ship, const FString& Pilot, const FString& Parts, const FString& Buffs, const FSlateFontInfo& Font)
	{
		const FSlateFontInfo Small = IkkiUiStyle::SmallFont();
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Name)).Font(Font).ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeBreakdownCell(Change, Small, ChangeColor, BreakdownColumnWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeBreakdownCell(Total, Font, IkkiUiStyle::Text(), BreakdownTotalWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeBreakdownCell(Ship, Small, IkkiUiStyle::Text(), BreakdownColumnWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeBreakdownCell(Pilot, Small, IkkiUiStyle::Pilot(), BreakdownColumnWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeBreakdownCell(Parts, Small, IkkiUiStyle::Gain(), BreakdownColumnWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeBreakdownCell(Buffs, Small, IkkiUiStyle::Accent(), BreakdownColumnWidth) ];
	}
}

void SIkkiStatBreakdownView::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::ButtonBrush())
		.BorderBackgroundColor(IkkiUiStyle::Card().CopyWithNewOpacity(0.5f))
		.Padding(IkkiUiStyle::Spacing * 1.5f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Stats de l'avion"))).Font(IkkiUiStyle::HeadingFont()).ColorAndOpacity(IkkiUiStyle::Accent())
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
			[
				SNew(STextBlock).Text_Lambda([this]() { return CaptionText; }).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				MakeBreakdownLine(FString(), FString(), IkkiUiStyle::TextDim(), TEXT("Total"), TEXT("Avion"), TEXT("Pilote"), TEXT("Pi\u00E8ces"), TEXT("Buffs"), IkkiUiStyle::SmallFont())
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SAssignNew(RowsBox, SVerticalBox)
			]
		]
	];
}

void SIkkiStatBreakdownView::Show(const FString& Caption, const TArray<FIkkiStatLine>& Current, const TArray<FIkkiStatLine>& Preview)
{
	CaptionText = FText::FromString(Caption);
	RowsBox->ClearChildren();
	const bool bCompare = Preview.Num() == Current.Num();
	for (int32 Index = 0; Index < Current.Num(); ++Index)
	{
		const FIkkiStatLine& Line = bCompare ? Preview[Index] : Current[Index];
		AddRow(*RowsBox, Line, Line.GetTotal() - Current[Index].GetTotal());
	}
}

void SIkkiStatBreakdownView::AddRow(SVerticalBox& Rows, const FIkkiStatLine& Line, float Change)
{
	Rows.AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
	[
		MakeBreakdownLine(Line.Name, DescribeBreakdownPart(Line, Change, true), Change > 0.f ? IkkiUiStyle::Gain() : IkkiUiStyle::Loss(),
			IkkiNumberText::WithUnit(IkkiNumberText::Make(Line.GetTotal() * Line.ShownSign), Line.Unit),
			DescribeBreakdownPart(Line, Line.Ship, false), DescribeBreakdownPart(Line, Line.Pilot, true), DescribeBreakdownPart(Line, Line.Parts, true), DescribeBreakdownPart(Line, Line.Buffs, true), IkkiUiStyle::BodyFont())
	];
	Rows.AddSlot().AutoHeight().Padding(0.f, 2.f, 0.f, 0.f)[ MakeBar(Line) ];
}

TSharedRef<SWidget> SIkkiStatBreakdownView::MakeBar(const FIkkiStatLine& Line)
{
	const TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
	auto AddShare = [&Bar](float Value, const FLinearColor& Color)
	{
		if (Value < BreakdownMinChange)
		{
			return; // Une part négative se lit dans les chiffres, pas dans la barre.
		}
		Bar->AddSlot().FillWidth(Value).Padding(0.f, 0.f, 2.f, 0.f)
		[
			SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(Color)
		];
	};
	AddShare(Line.Ship, IkkiUiStyle::Text());
	AddShare(Line.Pilot, IkkiUiStyle::Pilot());
	AddShare(Line.Parts, IkkiUiStyle::Gain());
	AddShare(Line.Buffs, IkkiUiStyle::Accent());
	return SNew(SBox).HeightOverride(BreakdownBarHeight)
		[
			SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(IkkiUiStyle::Background()).Padding(0.f)[ Bar ]
		];
}
