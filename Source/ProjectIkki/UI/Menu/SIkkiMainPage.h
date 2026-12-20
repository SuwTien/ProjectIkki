#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Page d'accueil : Héberger, Rejoindre, Jouer seul, Hangar, Réglages, Quitter. Les actions sont passées par le menu. */
class PROJECTIKKI_API SIkkiMainPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiMainPage) {}
		SLATE_EVENT(FSimpleDelegate, OnHost)
		SLATE_EVENT(FSimpleDelegate, OnJoin)
		SLATE_EVENT(FSimpleDelegate, OnSolo)
		SLATE_EVENT(FSimpleDelegate, OnHangar)
		SLATE_EVENT(FSimpleDelegate, OnSettings)
		SLATE_EVENT(FSimpleDelegate, OnQuit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
