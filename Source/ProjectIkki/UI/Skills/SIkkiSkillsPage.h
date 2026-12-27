#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/**
 * Onglet Compétences de la fenêtre de l'avion : toutes les compétences de la classe montée en haut (rang acheté
 * ou grisées, achat au hangar),
 * barre de raccourcis 1 à 0 en bas (glisser une compétence sur la barre, clic droit pour la retirer).
 */
class PROJECTIKKI_API SIkkiSkillsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillsPage) : _GameInstance(nullptr), _AtHangar(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Au hangar : on achète les rangs. */
		SLATE_ARGUMENT(bool, AtHangar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeSkillList(UGameInstance* GameInstance, const FString& Classes) const;
	TSharedRef<SWidget> MakeBar(UGameInstance* GameInstance, const FString& Classes) const;

	bool bAtHangar = false;
};
