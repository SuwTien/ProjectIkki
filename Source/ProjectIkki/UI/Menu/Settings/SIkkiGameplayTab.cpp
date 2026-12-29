#include "UI/Menu/Settings/SIkkiGameplayTab.h"

#include "Core/IkkiUserSettings.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SIkkiGameplayTab::Construct(const FArguments& InArgs)
{
	Settings.Reset(UIkkiUserSettings::Load());

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(this, &SIkkiGameplayTab::GetSensitivityText)
			.Font(IkkiUiStyle::BodyFont())
			.ColorAndOpacity(IkkiUiStyle::Text())
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing)
		[
			SNew(SBox)
			.WidthOverride(IkkiUiStyle::ButtonWidth * 1.5f)
			[
				SNew(SSlider)
				.Value(this, &SIkkiGameplayTab::GetSliderValue)
				.OnValueChanged(this, &SIkkiGameplayTab::OnSliderChanged)
				.OnMouseCaptureEnd(this, &SIkkiGameplayTab::Save)
				.OnControllerCaptureEnd(this, &SIkkiGameplayTab::Save)
			]
		]
	];
}

float SIkkiGameplayTab::GetSliderValue() const
{
	// Échelle progressive (même multiplication à chaque pas) : les petites valeurs restent faciles à régler malgré le grand maximum.
	return FMath::Loge(Settings->MouseSensitivity / UIkkiUserSettings::MinMouseSensitivity)
		/ FMath::Loge(UIkkiUserSettings::MaxMouseSensitivity / UIkkiUserSettings::MinMouseSensitivity);
}

void SIkkiGameplayTab::OnSliderChanged(float Value)
{
	Settings->MouseSensitivity = UIkkiUserSettings::MinMouseSensitivity
		* FMath::Pow(UIkkiUserSettings::MaxMouseSensitivity / UIkkiUserSettings::MinMouseSensitivity, Value);
}

void SIkkiGameplayTab::Save()
{
	Settings->Save();
}

FText SIkkiGameplayTab::GetSensitivityText() const
{
	return FText::FromString(FString::Printf(TEXT("Sensibilit\u00E9 de la souris : x%.2f"), Settings->MouseSensitivity));
}
