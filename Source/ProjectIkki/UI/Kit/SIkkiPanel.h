#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Panneau centré avec un titre, à la charte (IkkiUiStyle). Chaque page de menu en est un. */
class PROJECTIKKI_API SIkkiPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiPanel) {}
		SLATE_ATTRIBUTE(FText, Title)
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Le verre sombre et son trait lumineux, sans titre, autour d'un contenu. */
	static TSharedRef<SWidget> MakeGlass(const TSharedRef<SWidget>& Content);
};
