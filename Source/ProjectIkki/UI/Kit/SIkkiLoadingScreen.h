#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Écran de chargement à la charte : fond sombre et un texte au centre (« Chargement : ... »). */
class PROJECTIKKI_API SIkkiLoadingScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiLoadingScreen) {}
		SLATE_ARGUMENT(FText, Text)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
