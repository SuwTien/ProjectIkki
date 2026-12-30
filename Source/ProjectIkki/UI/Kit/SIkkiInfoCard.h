#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SCompoundWidget.h"

/** La fiche du jeu au survol, à la charte : icône et nom, lignes chiffrées, description, notes ; à droite, les additions s'il y en a. Largeur fixe, hauteur selon le contenu. */
class PROJECTIKKI_API SIkkiInfoCard : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiInfoCard) {}
		SLATE_ARGUMENT(FIkkiInfoCard, Info)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Une ligne chiffrée (nom, valeur, complément) ; une largeur à 0 : pas de colonne de complément, de bonus ou de valeur réelle. */
	static TSharedRef<SWidget> MakeLine(const FIkkiInfoLine& Line, const FSlateFontInfo& Font, float ExtraWidth, float BonusWidth = 0.f, float RealWidth = 0.f);

private:
	static TSharedRef<SWidget> MakeTable(const FIkkiInfoCard& Info);
	static TSharedRef<SWidget> MakeSums(const FIkkiInfoCard& Info);
	static TSharedRef<SWidget> MakeHeader(const FIkkiInfoCard& Info);
};
