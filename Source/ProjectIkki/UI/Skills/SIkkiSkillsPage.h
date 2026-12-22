#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/**
 * Onglet Compétences de la fenêtre de l'avion : compétences de la classe montée en haut,
 * barre de raccourcis 1 à 0 en bas (glisser une compétence sur la barre, clic droit pour la retirer).
 */
class PROJECTIKKI_API SIkkiSkillsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillsPage) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeSkillList(UGameInstance* GameInstance, TCHAR Class) const;
	TSharedRef<SWidget> MakeBar(UGameInstance* GameInstance, TCHAR Class) const;
};
