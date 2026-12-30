#include "UI/Kit/SIkkiStatBars.h"

#include "Core/IkkiNumberText.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float StatBarValueWidth = 92.f;
	constexpr float StatBarSmallWidth = 76.f;
	constexpr float StatBarHeight = 6.f;
	/** Écart trop petit pour être affiché (un chiffre après la virgule). */
	constexpr float StatBarMinGap = 0.05f;

	TSharedRef<STextBlock> MakeStatBarText(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color);
	}

	TSharedRef<SWidget> MakeStatBarCell(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color, float Width)
	{
		return SNew(SBox).MinDesiredWidth(Width).HAlign(HAlign_Right).VAlign(VAlign_Center)[ MakeStatBarText(Text, Font, Color) ];
	}

	/** Une ligne : nom, écart, valeur, dernière colonne. Sert aussi à l'en-tête. */
	TSharedRef<SWidget> MakeStatBarLine(const FString& Name, const FString& Gap, const FLinearColor& GapColor, const FString& Value,
		const FString& Extra, const FLinearColor& ExtraColor, const FSlateFontInfo& Font)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ MakeStatBarText(Name, Font, IkkiUiStyle::TextDim()) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeStatBarCell(Gap, IkkiUiStyle::SmallFont(), GapColor, StatBarSmallWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeStatBarCell(Value, Font, IkkiUiStyle::Text(), StatBarValueWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeStatBarCell(Extra, IkkiUiStyle::SmallFont(), ExtraColor, StatBarSmallWidth) ];
	}

	/** Parts de 0 à 1 : la partie commune aux deux valeurs, puis l'écart en couleur. */
	TSharedRef<SWidget> MakeStatBarGauge(float Share, float OwnShare, const FLinearColor& GapColor)
	{
		const TSharedRef<SHorizontalBox> Gauge = SNew(SHorizontalBox);
		auto AddShare = [&Gauge](float Part, const FLinearColor& Color)
		{
			if (Part > 0.f)
			{
				Gauge->AddSlot().FillWidth(Part)[ SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(Color) ];
			}
		};
		AddShare(FMath::Min(Share, OwnShare), IkkiUiStyle::Accent());
		AddShare(FMath::Abs(Share - OwnShare), GapColor);
		AddShare(1.f - FMath::Max(Share, OwnShare), FLinearColor::Transparent);
		return SNew(SBox).HeightOverride(StatBarHeight)
			[
				SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(IkkiUiStyle::Background()).Padding(0.f)[ Gauge ]
			];
	}
}

void SIkkiStatBars::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::ButtonBrush())
		.BorderBackgroundColor(IkkiUiStyle::Card().CopyWithNewOpacity(0.5f))
		.Padding(IkkiUiStyle::Spacing * 1.5f)
		[
			SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(RowsBox, SVerticalBox) ]
		]
	];
}

void SIkkiStatBars::Show(const FIkkiStatBarSheet& Sheet)
{
	RowsBox->ClearChildren();
	RowsBox->AddSlot().AutoHeight()[ MakeStatBarText(Sheet.Title, IkkiUiStyle::HeadingFont(), IkkiUiStyle::Accent()) ];
	RowsBox->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
	[
		SNew(STextBlock).Text(FText::FromString(Sheet.Caption)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim()).AutoWrapText(true)
	];
	if (Sheet.Bars.IsEmpty())
	{
		return;
	}
	const bool bCompared = Sheet.Bars.ContainsByPredicate([](const FIkkiStatBar& Bar) { return Bar.Own.IsSet(); });
	const bool bHasBonus = Sheet.Bars.ContainsByPredicate([](const FIkkiStatBar& Bar) { return !Bar.Bonus.IsEmpty(); });
	RowsBox->AddSlot().AutoHeight()
	[
		MakeStatBarLine(FString(), bCompared ? TEXT("\u00C9cart") : bHasBonus ? TEXT("Bonus") : TEXT(""), IkkiUiStyle::TextDim(), Sheet.ValueTitle, Sheet.ExtraTitle, IkkiUiStyle::Pilot(), IkkiUiStyle::SmallFont())
	];
	for (const FIkkiStatBar& Bar : Sheet.Bars)
	{
		AddBar(*RowsBox, Bar);
	}
}

void SIkkiStatBars::AddBar(SVerticalBox& Rows, const FIkkiStatBar& Bar)
{
	if (!Bar.Group.IsEmpty())
	{
		Rows.AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[ MakeStatBarText(Bar.Group, IkkiUiStyle::SmallFont(), IkkiUiStyle::Accent()) ];
	}
	const bool bHasText = !Bar.Text.IsEmpty();
	const float Own = Bar.Own.Get(Bar.Value);
	const float Gap = bHasText ? 0.f : Bar.Value - Own;
	const FLinearColor GapColor = (Gap > 0.f) != Bar.bLowerIsBetter ? IkkiUiStyle::Gain() : IkkiUiStyle::Loss();
	const bool bHasBonus = !Bar.Bonus.IsEmpty();
	const FString GapText = bHasBonus ? Bar.Bonus
		: FMath::Abs(Gap) < StatBarMinGap ? FString() : IkkiNumberText::WithPercent(IkkiNumberText::MakeSigned(Gap * Bar.ShownSign), Bar.Unit);
	const float ExtraGap = Bar.ExtraValue - Bar.OwnExtraValue.Get(Bar.ExtraValue);
	const FLinearColor ExtraColor = FMath::IsNearlyZero(ExtraGap, 0.001f) ? IkkiUiStyle::Pilot() : ExtraGap > 0.f ? IkkiUiStyle::Gain() : IkkiUiStyle::Loss();
	Rows.AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
	[
		MakeStatBarLine(Bar.Name, GapText, bHasBonus ? IkkiUiStyle::Gain() : GapColor,
			bHasText ? Bar.Text : IkkiNumberText::WithUnit(IkkiNumberText::Make(Bar.Value * Bar.ShownSign), Bar.Unit), Bar.Extra, ExtraColor, IkkiUiStyle::BodyFont())
	];
	if (bHasText)
	{
		return;
	}
	auto GetShare = [&Bar](float Value)
	{
		return Bar.Range.Size() > 0.f ? FMath::Clamp((Value - Bar.Range.Min) / Bar.Range.Size(), 0.f, 1.f) : 0.f;
	};
	Rows.AddSlot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)[ MakeStatBarGauge(GetShare(Bar.Value), GetShare(Own), GapColor) ];
}
