#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Ligne à choisir dans une liste (vaisseau, pièce, recette) : icône à gauche, nom, une ligne en bas et un petit texte à droite. Prend toute la largeur. */
class PROJECTIKKI_API SIkkiCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiCard) : _IsSelected(false), _IsDimmed(false), _IsOwned(false) {}
		SLATE_ARGUMENT(TSharedPtr<SWidget>, Icon)
		SLATE_ARGUMENT(FText, Name)
		SLATE_ARGUMENT(FText, Corner)
		SLATE_ATTRIBUTE(FText, Bottom)
		SLATE_ATTRIBUTE(bool, IsSelected)
		/** Éteinte : ne convient pas, ou pas encore possible. Reste cliquable pour voir le détail. */
		SLATE_ATTRIBUTE(bool, IsDimmed)
		/** Déjà à nous, plus rien à y faire : bien grisée, la ligne du bas en vert pour qu'elle saute aux yeux. */
		SLATE_ATTRIBUTE(bool, IsOwned)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	static constexpr float Height = 84.f;

private:
	TSharedRef<SWidget> MakeContent(const FArguments& InArgs) const;
	/** Part de lumière qui reste à la ligne : 1 = allumée. */
	float GetBrightness() const;
	FLinearColor Shade(const FLinearColor& Color) const;
	FReply HandleClicked();

	FSimpleDelegate OnClicked;
	TAttribute<bool> IsSelected;
	TAttribute<bool> IsDimmed;
	TAttribute<bool> IsOwned;
};
