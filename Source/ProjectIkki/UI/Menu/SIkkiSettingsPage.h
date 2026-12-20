#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiUserSettings;

/** Page Réglages : sensibilité de la souris (d'autres réglages viendront ici). Enregistre en quittant la page. */
class PROJECTIKKI_API SIkkiSettingsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSettingsPage) {}
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	float GetSliderValue() const;
	void OnSliderChanged(float Value);
	FText GetSensitivityText() const;
	void SaveAndBack();

	TStrongObjectPtr<UIkkiUserSettings> Settings;
	FSimpleDelegate OnBack;
};
