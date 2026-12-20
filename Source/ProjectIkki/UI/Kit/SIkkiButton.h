#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Bouton du jeu, à la charte (IkkiUiStyle). À réutiliser pour tous les menus. */
class PROJECTIKKI_API SIkkiButton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiButton)
		: _Width(0.f)
		, _IsSelected(false)
	{}
		SLATE_ARGUMENT(FText, Text)
		/** Largeur en pixels ; 0 = largeur standard de la charte. */
		SLATE_ARGUMENT(float, Width)
		/** Bouton actif (onglet ouvert) : couleur pleine ; sinon un peu éteint s'il est d'un groupe. */
		SLATE_ATTRIBUTE(bool, IsSelected)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply HandleClicked();

	FSlateColor GetColor() const;

	FSimpleDelegate OnClicked;
	TAttribute<bool> IsSelected;
	bool bInGroup = false;
};
