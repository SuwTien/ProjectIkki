#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IkkiMenuScreen.generated.h"

class APlayerController;
class SWidget;
class SWidgetSwitcher;
class SIkkiJoinPage;
class SIkkiHomePage;
class UIkkiMenuStage;

/**
 * Menu d'accueil affiché par-dessus le terrain : enchaîne les pages (accueil, rejoindre, réglages)
 * et branche leurs boutons sur les actions (UIkkiOnlineSessions). Ne dessine rien lui-même.
 */
UCLASS()
class PROJECTIKKI_API UIkkiMenuScreen : public UObject
{
	GENERATED_BODY()

public:
	void Show(APlayerController* Controller);
	void Hide();

private:
	void ShowPage(int32 Index);
	void Host();
	void OpenJoin();
	void Solo();
	void Quit();
	void OpenHome();
	void OpenSettings();
	/** Personnage exposé au milieu de l'accueil ; None = personne. */
	void ShowCharacter(FName LookId);

	TWeakObjectPtr<APlayerController> Owner;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SWidgetSwitcher> Pages;
	TSharedPtr<SIkkiJoinPage> JoinPage;

	/** Personnage exposé dans le décor. */
	UPROPERTY()
	TObjectPtr<UIkkiMenuStage> Stage;

	TSharedPtr<SIkkiHomePage> HomePage;
};
