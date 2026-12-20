#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Page Réglages : onglets Graphismes, Gameplay, Touches, et Retour. */
class PROJECTIKKI_API SIkkiSettingsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSettingsPage) {}
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
