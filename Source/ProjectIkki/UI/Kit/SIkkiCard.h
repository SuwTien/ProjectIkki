#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Carte à choisir dans une liste (objet, recette) : grande icône, texte en coin, nom et une ligne en bas. */
class PROJECTIKKI_API SIkkiCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiCard) : _IsSelected(false), _IsDimmed(false) {}
		SLATE_ARGUMENT(TSharedPtr<SWidget>, Icon)
		SLATE_ARGUMENT(FText, Name)
		SLATE_ARGUMENT(FText, Corner)
		SLATE_ATTRIBUTE(FText, Bottom)
		SLATE_ATTRIBUTE(bool, IsSelected)
		/** Éteinte : ne convient pas, ou pas encore possible. Reste cliquable pour voir le détail. */
		SLATE_ATTRIBUTE(bool, IsDimmed)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	static constexpr float Width = 216.f;
	static constexpr float Height = 190.f;

private:
	FReply HandleClicked();

	FSimpleDelegate OnClicked;
	TAttribute<bool> IsSelected;
	TAttribute<bool> IsDimmed;
};
