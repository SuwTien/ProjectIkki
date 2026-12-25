#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

struct FButtonStyle;

/** Bouton du jeu, à la charte (IkkiUiStyle). À réutiliser pour tous les menus. */
class PROJECTIKKI_API SIkkiButton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiButton)
		: _Width(0.f)
		, _IsSelected(false)
		, _Primary(false)
	{}
		SLATE_ARGUMENT(FText, Text)
		/** Largeur en pixels ; 0 = largeur standard de la charte. */
		SLATE_ARGUMENT(float, Width)
		/** Bouton actif (onglet ouvert) : couleur pleine ; sinon un peu éteint s'il est d'un groupe. */
		SLATE_ATTRIBUTE(bool, IsSelected)
		/** Action principale de la page (Acheter, Fabriquer, Oui) : couleur vive. */
		SLATE_ARGUMENT(bool, Primary)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Style Slate à coins coupés, plus clair sous la souris ; partagé avec SIkkiCard. */
	static const FButtonStyle& GetStyle();

private:
	FReply HandleClicked();

	FSlateColor GetColor() const;

	FSimpleDelegate OnClicked;
	TAttribute<bool> IsSelected;
	bool bInGroup = false;
	bool bPrimary = false;
};
