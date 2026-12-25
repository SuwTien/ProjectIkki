#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SWrapBox;
struct FIkkiItemDefinition;

/** Contenu commun des boutiques à liste (objets, atelier) : cartes à gauche, détail de la carte choisie à droite. */
class PROJECTIKKI_API SIkkiShopBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopBrowser) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void AddCard(const TSharedRef<SWidget>& Card);
	void SetDetail(const TSharedRef<SWidget>& Detail);

	/** Icône d'un objet, à la taille demandée. */
	static TSharedRef<SWidget> MakeItemIcon(const FIkkiItemDefinition& Item, float Size);

	/** Haut d'un détail : grande icône, nom, classes et niveau, description ; Extra dessous, puis prix et bouton d'action. */
	static TSharedRef<SWidget> MakeDetail(const FIkkiItemDefinition& Item, const TSharedRef<SWidget>& Extra, int32 Price,
		const TCHAR* ActionLabel, const FSimpleDelegate& OnAction);

	/** Une ligne du détail : texte à gauche, valeur à droite. */
	static TSharedRef<SWidget> MakeLine(const FText& Label, const TAttribute<FText>& Value);

	static constexpr float CardIconSize = 76.f;

private:
	TSharedPtr<SWrapBox> Cards;
	TSharedPtr<SBox> DetailBox;
};
