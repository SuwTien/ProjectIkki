#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APawn;
class SBox;
class SIkkiTabs;
class UGameInstance;

/**
 * Fenêtre de l'avion, la même en vol et au hangar, en cinq onglets : Vaisseaux (ceux qu'on a achetés), Mon avion (pièces, sac et stats),
 * Compétences (liste et barre 1 à 0), Niveau et stats, Maîtrises (niveaux gagnés à l'usage). I ouvre Mon avion, K ouvre Compétences ;
 * la même touche sur l'onglet ouvert ferme la fenêtre (voir WantsCloseFor).
 */
class PROJECTIKKI_API SIkkiAircraftWindow : public SCompoundWidget
{
public:
	enum ETab : int32 { TabShips, TabEquipment, TabSkills, TabStats, TabMasteries };

	SLATE_BEGIN_ARGS(SIkkiAircraftWindow) : _GameInstance(nullptr), _Pawn(nullptr), _AtHangar(false), _InitialTab(TabEquipment) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Avion du joueur (nul au hangar). */
		SLATE_ARGUMENT(APawn*, Pawn)
		/** Au hangar : on achète ses compétences et on rend ses points. Le vaisseau et ses pièces, eux, se changent partout en ville. */
		SLATE_ARGUMENT(bool, AtHangar)
		SLATE_ARGUMENT(int32, InitialTab)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SelectTab(int32 Tab);

	/** Vrai si la touche de cet onglet doit fermer la fenêtre (il est déjà ouvert). */
	bool WantsCloseFor(int32 Tab) const;

private:
	/** Vaisseaux, Compétences et Maîtrises sont refaits à chaque ouverture : achats, et classe changée avec le vaisseau. */
	void HandleTabSelected(int32 Tab);

	TWeakObjectPtr<UGameInstance> GameInstance;
	bool bAtHangar = false;
	bool bInTown = false;
	TSharedPtr<SIkkiTabs> Tabs;
	TSharedPtr<SBox> ShipsBox;
	TSharedPtr<SBox> SkillsBox;
	TSharedPtr<SBox> MasteriesBox;
};
