#include "UI/Menu/SIkkiSettingsPage.h"

#include "Core/IkkiUserSettings.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Kit/SIkkiPanel.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiSettingsPage::Construct(const FArguments& InArgs)
{
	Settings.Reset(UIkkiUserSettings::Load());
	OnBack = InArgs._OnBack;

	ChildSlot
	[
		SNew(SIkkiPanel)
		.Title(FText::FromString(TEXT("R\u00C9GLAGES")))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(this, &SIkkiSettingsPage::GetSensitivityText)
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing)
			[
				SNew(SBox)
				.WidthOverride(IkkiUiStyle::ButtonWidth)
				[
					SNew(SSlider)
					.Value(this, &SIkkiSettingsPage::GetSliderValue)
					.OnValueChanged(this, &SIkkiSettingsPage::OnSliderChanged)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing)
			[
				SNew(SIkkiButton)
				.Text(FText::FromString(TEXT("Retour")))
				.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiSettingsPage::SaveAndBack))
			]
		]
	];
}

float SIkkiSettingsPage::GetSliderValue() const
{
	return FMath::GetRangePct(UIkkiUserSettings::MinMouseSensitivity, UIkkiUserSettings::MaxMouseSensitivity, Settings->MouseSensitivity);
}

void SIkkiSettingsPage::OnSliderChanged(float Value)
{
	Settings->MouseSensitivity = FMath::Lerp(UIkkiUserSettings::MinMouseSensitivity, UIkkiUserSettings::MaxMouseSensitivity, Value);
}

FText SIkkiSettingsPage::GetSensitivityText() const
{
	return FText::FromString(FString::Printf(TEXT("Sensibilit\u00E9 de la souris : x%.2f"), Settings->MouseSensitivity));
}

void SIkkiSettingsPage::SaveAndBack()
{
	Settings->Save();
	OnBack.ExecuteIfBound();
}
