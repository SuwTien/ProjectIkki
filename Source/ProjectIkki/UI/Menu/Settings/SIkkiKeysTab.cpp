#include "UI/Menu/Settings/SIkkiKeysTab.h"

#include "Core/IkkiInputSetup.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiKeysTab::Construct(const FArguments& InArgs)
{
	TArray<TPair<FText, FText>> Rows;
	UIkkiInputSetup::GetKeyHelp(Rows);

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const TPair<FText, FText>& Row : Rows)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Text(Row.Key).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text())
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock).Text(Row.Value).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Accent())
			]
		];
	}

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox)
			.WidthOverride(560.f)
			.MaxDesiredHeight(340.f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[ List ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Les touches seront modifiables plus tard.")))
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::TextDim())
		]
	];
}
