#include "UI/Kit/SIkkiInfoCard.h"

#include "Algo/AnyOf.h"
#include "UI/Kit/SIkkiIcon.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float InfoCardWidth = 330.f;
	constexpr float InfoCardIconSize = 56.f;
	constexpr float InfoCardPadding = 16.f;
	/** Colonne des additions, à droite. */
	constexpr float InfoSumsWidth = 320.f;
	constexpr float InfoSumsGap = 24.f;
	constexpr float InfoCardExtraWidth = 52.f;
	constexpr float InfoCardBonusWidth = 54.f;
	/** Avec des valeurs réelles : la fiche s'élargit, et le bonus est entre parenthèses. */
	constexpr float InfoCardRealWidth = 82.f;
	constexpr float InfoCardRealBonusWidth = 76.f;
	constexpr float InfoCardWideWidth = 460.f;
	/** Tableau : largeur du chiffre et de son écart, dans chaque colonne. */
	constexpr float InfoTableValueWidth = 80.f;
	constexpr float InfoTableExtraWidth = 42.f;
	/** En plus par colonne, quand il y a des valeurs réelles. */
	constexpr float InfoTableRealWidth = 72.f;
	constexpr float InfoTableBonusWidth = 72.f;

	bool HasTableReals(const FIkkiInfoCard& Info)
	{
		return Algo::AnyOf(Info.TableRows, [](const FIkkiInfoRow& Row)
		{
			return Algo::AnyOf(Row.Cells, [](const FIkkiInfoLine& Cell) { return !Cell.Real.IsEmpty(); });
		});
	}

	TSharedRef<SWidget> MakeInfoTableCell(const FString& Text, const FLinearColor& Color, float Width)
	{
		return SNew(SBox).WidthOverride(Width).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(Color)
			];
	}

	TSharedRef<STextBlock> MakeInfoText(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color).AutoWrapText(true);
	}

	/** Trait fin entre deux parties de la fiche. */
	void AddInfoSeparator(SVerticalBox& Box)
	{
		Box.AddSlot().AutoHeight().Padding(0.f, 8.f)
		[
			SNew(SBox).HeightOverride(1.f)
			[
				SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(IkkiUiStyle::Line().CopyWithNewOpacity(0.35f))
			]
		];
	}
}

void SIkkiInfoCard::Construct(const FArguments& InArgs)
{
	const FIkkiInfoCard& Info = InArgs._Info;
	const FSlateFontInfo Small = IkkiUiStyle::SmallFont();
	const bool bHasReal = Algo::AnyOf(Info.Lines, [](const FIkkiInfoLine& Line) { return !Line.Real.IsEmpty(); });
	const float CardWidth = FMath::Max(bHasReal ? InfoCardWideWidth : InfoCardWidth,
		InfoCardWidth + (HasTableReals(Info) ? Info.TableColumns.Num() * (InfoTableRealWidth + InfoTableBonusWidth) : 0.f));
	const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight()[ MakeHeader(Info) ];

	if (!Info.TableRows.IsEmpty())
	{
		AddInfoSeparator(*Box);
		Box->AddSlot().AutoHeight()[ MakeTable(Info) ];
	}
	if (!Info.Lines.IsEmpty())
	{
		AddInfoSeparator(*Box);
		const bool bHasExtra = Algo::AnyOf(Info.Lines, [](const FIkkiInfoLine& Line) { return !Line.Extra.IsEmpty(); });
		const bool bHasBonus = Algo::AnyOf(Info.Lines, [](const FIkkiInfoLine& Line) { return !Line.Bonus.IsEmpty(); });
		for (const FIkkiInfoLine& Line : Info.Lines)
		{
			Box->AddSlot().AutoHeight().Padding(0.f, 1.f)[ MakeLine(Line, Small, bHasExtra ? InfoCardExtraWidth : 0.f,
				bHasReal ? InfoCardRealBonusWidth : bHasBonus ? InfoCardBonusWidth : 0.f, bHasReal ? InfoCardRealWidth : 0.f) ];
		}
	}
	if (!Info.Description.IsEmpty())
	{
		AddInfoSeparator(*Box);
		Box->AddSlot().AutoHeight()[ MakeInfoText(Info.Description, Small, IkkiUiStyle::TextDim()) ];
	}
	if (!Info.Notes.IsEmpty())
	{
		AddInfoSeparator(*Box);
		for (const FIkkiInfoNote& Note : Info.Notes)
		{
			Box->AddSlot().AutoHeight()[ MakeInfoText(Note.Text, Small, Note.Color) ];
		}
	}

	const TSharedRef<SHorizontalBox> Columns = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.f)[ Box ];
	if (!Info.Sums.IsEmpty())
	{
		Columns->AddSlot().AutoWidth().Padding(InfoSumsGap, 0.f, 0.f, 0.f)[ SNew(SBox).WidthOverride(InfoSumsWidth)[ MakeSums(Info) ] ];
	}

	ChildSlot
	[
		SNew(SBox).WidthOverride(CardWidth + (Info.Sums.IsEmpty() ? 0.f : InfoSumsGap + InfoSumsWidth))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(IkkiUiStyle::ButtonBrush())
				.BorderBackgroundColor(IkkiUiStyle::Panel().CopyWithNewOpacity(0.97f))
				.Padding(InfoCardPadding)
				[
					Columns
				]
			]
			+ SOverlay::Slot()
			[
				SNew(SImage).Image(IkkiUiStyle::ButtonLineBrush()).ColorAndOpacity(IkkiUiStyle::Line()).Visibility(EVisibility::HitTestInvisible)
			]
		]
	];
}

TSharedRef<SWidget> SIkkiInfoCard::MakeTable(const FIkkiInfoCard& Info)
{
	const TSharedRef<SVerticalBox> Table = SNew(SVerticalBox);
	auto AddRow = [&Table](const FString& Name) -> TSharedRef<SHorizontalBox>
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Text(FText::FromString(Name)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			];
		Table->AddSlot().AutoHeight().Padding(0.f, 1.f)[ Row ];
		return Row;
	};

	// Le titre finit au même endroit que les chiffres ; l'écart avec la pièce montée est à leur droite.
	const bool bHasReal = HasTableReals(Info);
	const TSharedRef<SHorizontalBox> Titles = AddRow(FString());
	for (const FString& Column : Info.TableColumns)
	{
		Titles->AddSlot().AutoWidth()[ MakeInfoTableCell(Column, IkkiUiStyle::Accent(), InfoTableValueWidth) ];
		Titles->AddSlot().AutoWidth()[ SNew(SBox).WidthOverride(InfoTableExtraWidth + (bHasReal ? InfoTableRealWidth + InfoTableBonusWidth : 0.f)) ];
	}
	for (const FIkkiInfoRow& Line : Info.TableRows)
	{
		const TSharedRef<SHorizontalBox> Row = AddRow(Line.Name);
		for (const FIkkiInfoLine& Cell : Line.Cells)
		{
			Row->AddSlot().AutoWidth()[ MakeInfoTableCell(Cell.Value, IkkiUiStyle::Text(), InfoTableValueWidth) ];
			if (bHasReal)
			{
				Row->AddSlot().AutoWidth()[ MakeInfoTableCell(Cell.Real, Cell.BonusColor, InfoTableRealWidth) ];
				Row->AddSlot().AutoWidth()[ MakeInfoTableCell(Cell.Bonus, Cell.BonusColor, InfoTableBonusWidth) ];
			}
			Row->AddSlot().AutoWidth()[ MakeInfoTableCell(Cell.Extra, Cell.ExtraColor, InfoTableExtraWidth) ];
		}
	}
	return Table;
}

TSharedRef<SWidget> SIkkiInfoCard::MakeSums(const FIkkiInfoCard& Info)
{
	const TSharedRef<SVerticalBox> Sums = SNew(SVerticalBox);
	Sums->AddSlot().AutoHeight()[ MakeInfoText(Info.SumsTitle, IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim()) ];
	for (const TArray<FIkkiInfoLine>& Sum : Info.Sums)
	{
		AddInfoSeparator(*Sums);
		for (const FIkkiInfoLine& Line : Sum)
		{
			Sums->AddSlot().AutoHeight().Padding(0.f, 1.f)[ MakeLine(Line, Line.bTotal ? IkkiUiStyle::BodyFont() : IkkiUiStyle::SmallFont(), 0.f) ];
		}
	}
	return Sums;
}

TSharedRef<SWidget> SIkkiInfoCard::MakeHeader(const FIkkiInfoCard& Info)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, 0.f, IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SIkkiIcon).Size(InfoCardIconSize).Color(FSlateColor(Info.IconColor)).PhotoTint(Info.IconPhotoTint)
			.ShortName(Info.IconLetters).IconName(Info.IconName)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ MakeInfoText(Info.Title, IkkiUiStyle::BodyFont(), IkkiUiStyle::Accent()) ]
			+ SVerticalBox::Slot().AutoHeight()[ MakeInfoText(Info.Subtitle, IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim()) ]
		];
}

TSharedRef<SWidget> SIkkiInfoCard::MakeLine(const FIkkiInfoLine& Line, const FSlateFontInfo& Font, float ExtraWidth, float BonusWidth, float RealWidth)
{
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(STextBlock).Text(FText::FromString(Line.Name)).Font(Font).ColorAndOpacity(Line.bTotal ? IkkiUiStyle::Accent() : IkkiUiStyle::TextDim())
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(STextBlock).Text(FText::FromString(Line.Value)).Font(Font).ColorAndOpacity(Line.bTotal ? IkkiUiStyle::Accent() : Line.ValueColor)
		];
	auto AddColumn = [&Row, &Font](const FString& Text, const FLinearColor& Color, float Width)
	{
		if (Width > 0.f)
		{
			Row->AddSlot().AutoWidth()
			[
				SNew(SBox).WidthOverride(Width).HAlign(HAlign_Right)
				[
					SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color)
				]
			];
		}
	};
	AddColumn(Line.Real, Line.BonusColor, RealWidth);
	AddColumn(Line.Bonus, Line.BonusColor, BonusWidth);
	AddColumn(Line.Extra, Line.ExtraColor, ExtraWidth);
	return Row;
}
