#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SCompoundWidget.h"

/** La fiche du jeu au survol, à la charte : icône et nom, lignes chiffrées, description, notes. Largeur fixe, hauteur selon le contenu. */
class PROJECTIKKI_API SIkkiInfoCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiInfoCard) {}
		SLATE_ARGUMENT(FIkkiInfoCard, Info)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Une ligne chiffrée (nom, valeur, complément) ; ExtraWidth = 0 : pas de colonne de complément. */
	static TSharedRef<SWidget> MakeLine(const FIkkiInfoLine& Line, const FSlateFontInfo& Font, float ExtraWidth);

private:
	static TSharedRef<SWidget> MakeTable(const FIkkiInfoCard& Info);
	static TSharedRef<SWidget> MakeHeader(const FIkkiInfoCard& Info);
};
