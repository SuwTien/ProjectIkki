#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APawn;
class UGameInstance;

/**
 * Fenêtre des compétences (touche K) : stats de l'avion à gauche (buffs compris, mises à jour en direct),
 * niveau et points à placer au milieu, compétences de la classe à droite, barre de raccourcis 1 à 0 en bas.
 */
class PROJECTIKKI_API SIkkiSkillWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillWindow) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Avion du joueur, pour ses stats (peut être nul). */
		SLATE_ARGUMENT(APawn*, Pawn)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeSkillList(UGameInstance* GameInstance, TCHAR Class) const;
	TSharedRef<SWidget> MakeBar(UGameInstance* GameInstance, TCHAR Class) const;
	TSharedRef<SWidget> MakeStats(APawn* Pawn, TCHAR Class) const;
};
