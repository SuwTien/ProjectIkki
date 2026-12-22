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
class SIkkiShopPage;
class SIkkiHangarPage;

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
	void TakeOff();
	/** Lance une partie seule avec ces options d'adresse. */
	void StartSolo(const FString& Options);
	void Quit();
	void OpenHangar();
	void OpenShop(int32 ItemType);
	void OpenHome();
	void OpenSettings();
	/** Personnage exposé au milieu de l'accueil ; None = personne. */
	void ShowCharacter(FName LookId);

	TWeakObjectPtr<APlayerController> Owner;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SWidgetSwitcher> Pages;
	TSharedPtr<SIkkiJoinPage> JoinPage;

	/** Vaisseau ou personnage exposé dans le décor. */
	UPROPERTY()
	TObjectPtr<UIkkiMenuStage> Stage;

	TSharedPtr<SIkkiHomePage> HomePage;
	TSharedPtr<SIkkiShopPage> ShopPageWidget;
	TSharedPtr<SIkkiHangarPage> HangarPageWidget;
};
