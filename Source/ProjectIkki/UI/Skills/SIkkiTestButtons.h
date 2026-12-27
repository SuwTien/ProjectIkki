#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/** Boutons d'essai (onglet Niveau et stats) : gagner des niveaux et des crédits d'un coup. Jamais dans les releases. */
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

	TWeakObjectPtr<UGameInstance> GameInstance;
};
