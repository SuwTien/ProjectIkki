#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class SVerticalBox;
class UIkkiOnlineSessions;

/** Page Rejoindre : amis Steam connectés (bouton Rejoindre pour chacun, liste relue toutes les 5 s), et rejoindre par IP pour les tests. */
class PROJECTIKKI_API SIkkiJoinPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiJoinPage) {}
		SLATE_ARGUMENT(UIkkiOnlineSessions*, Sessions)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Relit la liste d'amis (à chaque ouverture de la page). */
	void Refresh();

private:
	void RebuildFriendList();
	EActiveTimerReturnType AutoRefresh(double InCurrentTime, float InDeltaTime);
	FText GetStatusText() const;
	void JoinByAddress();

	TWeakObjectPtr<UIkkiOnlineSessions> Sessions;
	TSharedPtr<SVerticalBox> FriendList;
	TSharedPtr<SEditableTextBox> AddressBox;
};
