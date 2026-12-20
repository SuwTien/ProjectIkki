#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class UIkkiUserSettings;

/** Onglet Gameplay : sensibilité de la souris (enregistrée dès qu'on lâche le curseur). */
class PROJECTIKKI_API SIkkiGameplayTab : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiGameplayTab) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	float GetSliderValue() const;
	void OnSliderChanged(float Value);
	void Save();
	FText GetSensitivityText() const;

	TStrongObjectPtr<UIkkiUserSettings> Settings;
};
