#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APawn;
class UGameInstance;

/**
 * Onglet Niveau et stats de la fenêtre de l'avion : stats de l'avion à gauche (buffs compris, relues en direct ;
 * en vol seulement), niveau, XP et points à placer à droite (SIkkiStatPoints).
 */
class PROJECTIKKI_API SIkkiStatsPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiStatsPage) : _GameInstance(nullptr), _Pawn(nullptr), _AtHangar(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Avion du joueur, pour ses stats (nul au hangar). */
		SLATE_ARGUMENT(APawn*, Pawn)
		/** Au hangar : on peut rendre ses points. */
		SLATE_ARGUMENT(bool, AtHangar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
