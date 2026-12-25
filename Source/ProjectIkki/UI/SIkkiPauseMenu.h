#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Page ouverte par Échap en jeu (en ville et en vol) : Reprendre, Accueil, Quitter le jeu. Le jeu continue derrière. */
class PROJECTIKKI_API SIkkiPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiPauseMenu) {}
		SLATE_EVENT(FSimpleDelegate, OnResume)
		SLATE_EVENT(FSimpleDelegate, OnHome)
		SLATE_EVENT(FSimpleDelegate, OnQuit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
