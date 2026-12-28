#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Carte à choisir dans une liste (objet, recette, vaisseau) : icône, texte en coin, nom et une ligne en bas. En hauteur, ou couchée (Row). */
class PROJECTIKKI_API SIkkiCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiCard) : _IsSelected(false), _IsDimmed(false), _Row(false) {}
		SLATE_ARGUMENT(TSharedPtr<SWidget>, Icon)
		SLATE_ARGUMENT(FText, Name)
		SLATE_ARGUMENT(FText, Corner)
		SLATE_ATTRIBUTE(FText, Bottom)
		SLATE_ATTRIBUTE(bool, IsSelected)
		/** Éteinte : ne convient pas, ou pas encore possible. Reste cliquable pour voir le détail. */
		SLATE_ATTRIBUTE(bool, IsDimmed)
		/** Couchée, pour une liste sur une colonne : l'icône à gauche, le texte à côté, toute la largeur offerte. */
		SLATE_ARGUMENT(bool, Row)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	static constexpr float Width = 216.f;
	static constexpr float Height = 190.f;
	static constexpr float RowHeight = 84.f;

private:
	static TSharedRef<SWidget> MakeColumnContent(const FArguments& InArgs);
	static TSharedRef<SWidget> MakeRowContent(const FArguments& InArgs);
	FReply HandleClicked();

	FSimpleDelegate OnClicked;
	TAttribute<bool> IsSelected;
	TAttribute<bool> IsDimmed;
};
