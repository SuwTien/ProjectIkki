#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APawn;
class SBox;
class SIkkiTabs;
class UGameInstance;

/**
 * Fenêtre de l'avion, la même en vol et au hangar, en trois onglets : Équipement (inventaire),
 * Compétences (liste et barre 1 à 0), Niveau et stats. I ouvre Équipement, K ouvre Compétences ;
 * la même touche sur l'onglet ouvert ferme la fenêtre (voir WantsCloseFor).
 */
class PROJECTIKKI_API SIkkiAircraftWindow : public SCompoundWidget
{
public:
	enum ETab : int32 { TabEquipment, TabSkills, TabStats };

	SLATE_BEGIN_ARGS(SIkkiAircraftWindow) : _GameInstance(nullptr), _Pawn(nullptr), _AtHangar(false), _InitialTab(TabEquipment) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Avion du joueur (nul au hangar). */
		SLATE_ARGUMENT(APawn*, Pawn)
		/** Au hangar : on achète ses compétences et on rend ses points. L'armure, elle, se change partout en ville. */
		SLATE_ARGUMENT(bool, AtHangar)
		SLATE_ARGUMENT(int32, InitialTab)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SelectTab(int32 Tab);

	/** Vrai si la touche de cet onglet doit fermer la fenêtre (il est déjà ouvert). */
	bool WantsCloseFor(int32 Tab) const;

private:
	/** L'onglet Compétences est refait à chaque ouverture : la classe a pu changer avec l'armure. */
	void HandleTabSelected(int32 Tab);

	TWeakObjectPtr<UGameInstance> GameInstance;
	bool bAtHangar = false;
	TSharedPtr<SIkkiTabs> Tabs;
	TSharedPtr<SBox> SkillsBox;
};
