#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/**
 * Boutons d'essai (onglet Niveau et stats) : gagner des niveaux, des crédits, des cartes et des niveaux de maîtrise d'un coup.
 * Aussi dans les releases pour l'instant, pour les tests de Ced avec son frère (29/12) : à retirer avant une vraie sortie.
 */
class PROJECTIKKI_API SIkkiTestButtons : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiTestButtons) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** Donne juste l'expérience qu'il faut pour monter de TestLevels niveaux. */
	void GainLevels();
	void GainCredits();
	/** Des cartes de préfixe et de suffixe (IkkiAffixCards). */
	void GainCards();
	void GainMasteries();

	TWeakObjectPtr<UGameInstance> GameInstance;
};
