#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APawn;
class UGameInstance;

/**
 * Fenêtre des compétences (touche K, en vol et au hangar) : stats de l'avion à gauche (buffs compris, mises à jour en direct),
 * niveau et points à placer au milieu, compétences de la classe à droite, barre de raccourcis 1 à 0 en bas.
 */
class PROJECTIKKI_API SIkkiSkillWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillWindow) : _GameInstance(nullptr), _Pawn(nullptr), _AtHangar(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Avion du joueur, pour ses stats (peut être nul). */
		SLATE_ARGUMENT(APawn*, Pawn)
		/** Ouverte au hangar : on peut y rendre ses points. */
		SLATE_ARGUMENT(bool, AtHangar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeSkillList(UGameInstance* GameInstance, TCHAR Class) const;
	TSharedRef<SWidget> MakeBar(UGameInstance* GameInstance, TCHAR Class) const;
	TSharedRef<SWidget> MakeStats(APawn* Pawn, TCHAR Class) const;
};
