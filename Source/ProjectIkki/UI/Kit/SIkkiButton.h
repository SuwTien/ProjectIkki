#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Bouton du jeu, à la charte (IkkiUiStyle). À réutiliser pour tous les menus. */
class PROJECTIKKI_API SIkkiButton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiButton) {}
		SLATE_ARGUMENT(FText, Text)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply HandleClicked();

	FSimpleDelegate OnClicked;
};
