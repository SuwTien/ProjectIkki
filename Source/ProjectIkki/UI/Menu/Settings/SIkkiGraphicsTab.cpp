#include "UI/Menu/Settings/SIkkiGraphicsTab.h"

#include "GameFramework/GameUserSettings.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float ChoiceWidth = 150.f;

	UGameUserSettings* GetEngineSettings()
	{
		return UGameUserSettings::GetGameUserSettings();
	}

	TSharedRef<SWidget> MakeTitle(const TCHAR* Text)
	{
		return SNew(STextBlock).Text(FText::FromString(Text)).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Text());
	}
}

void SIkkiGraphicsTab::Construct(const FArguments& InArgs)
{
	static const TCHAR* const QualityNames[] = { TEXT("Bas"), TEXT("Moyen"), TEXT("Haut"), TEXT("\u00C9pique") };

	TSharedRef<SHorizontalBox> QualityRow = SNew(SHorizontalBox);
	for (int32 Level = 0; Level < UE_ARRAY_COUNT(QualityNames); ++Level)
	{
		QualityRow->AddSlot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(QualityNames[Level]))
			.Width(ChoiceWidth)
			.IsSelected(this, &SIkkiGraphicsTab::IsQuality, Level)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiGraphicsTab::SetQuality, Level))
		];
	}

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)[ MakeTitle(TEXT("Qualit\u00E9")) ]
		+ SVerticalBox::Slot().AutoHeight()[ QualityRow ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing * 2.f, 0.f, IkkiUiStyle::Spacing)[ MakeTitle(TEXT("Affichage")) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Plein \u00E9cran")))
				.Width(ChoiceWidth * 1.4f)
				.IsSelected(this, &SIkkiGraphicsTab::IsFullscreen, true)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiGraphicsTab::SetFullscreen, true))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(IkkiUiStyle::Spacing * 0.5f, 0.f)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Fen\u00EAtre")))
				.Width(ChoiceWidth * 1.4f)
				.IsSelected(this, &SIkkiGraphicsTab::IsFullscreen, false)
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiGraphicsTab::SetFullscreen, false))
			]
		]
	];
}

void SIkkiGraphicsTab::SetQuality(int32 Level)
{
	if (UGameUserSettings* Settings = GetEngineSettings())
	{
		Settings->SetOverallScalabilityLevel(Level);
		Settings->ApplySettings(false);
	}
}

bool SIkkiGraphicsTab::IsQuality(int32 Level) const
{
	const UGameUserSettings* Settings = GetEngineSettings();
	return Settings && Settings->GetOverallScalabilityLevel() == Level;
}

void SIkkiGraphicsTab::SetFullscreen(bool bFullscreen)
{
	if (UGameUserSettings* Settings = GetEngineSettings())
	{
		// Plein écran fenêtré : bascule rapide, sans changer la résolution du bureau.
		Settings->SetFullscreenMode(bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		Settings->ApplySettings(false);
	}
}

bool SIkkiGraphicsTab::IsFullscreen(bool bFullscreen) const
{
	const UGameUserSettings* Settings = GetEngineSettings();
	return Settings && ((Settings->GetFullscreenMode() != EWindowMode::Windowed) == bFullscreen);
}
