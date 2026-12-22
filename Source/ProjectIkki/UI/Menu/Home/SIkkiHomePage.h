#pragma once

#include "CoreMinimal.h"
#include "UI/Menu/Home/SIkkiCharacterForm.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SVerticalBox;

/**
 * Page d'accueil : les personnages à gauche, celui qu'on a choisi au milieu (dans le décor, voir UIkkiMenuStage),
 * Solo, Héberger et Rejoindre à droite ; en bas, Nouveau, Réinitialiser, Effacer, Hangar, Réglages et Quitter.
 * Les actions qui quittent la page sont passées par le menu.
 */
class PROJECTIKKI_API SIkkiHomePage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiHomePage) : _Roster(nullptr), _Looks(nullptr) {}
		SLATE_ARGUMENT(UIkkiCharacterRoster*, Roster)
		SLATE_ARGUMENT(UIkkiLookCatalog*, Looks)
		/** Apparence à montrer dans le décor ; None = personne. */
		SLATE_EVENT(FIkkiOnLookPicked, OnShowLook)
		SLATE_EVENT(FSimpleDelegate, OnSolo)
		SLATE_EVENT(FSimpleDelegate, OnHost)
		SLATE_EVENT(FSimpleDelegate, OnJoin)
		SLATE_EVENT(FSimpleDelegate, OnHangar)
		SLATE_EVENT(FSimpleDelegate, OnSettings)
		SLATE_EVENT(FSimpleDelegate, OnQuit)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** À chaque arrivée sur la page : montre le personnage choisi, ou la création s'il n'y en a aucun. */
	void Open();

private:
	TSharedRef<SWidget> MakePlayPanel(const FArguments& InArgs) const;
	TSharedRef<SWidget> MakeBottomBar(const FArguments& InArgs);
	void RebuildList();
	void SelectCharacter(int32 Id);
	bool IsActive(int32 Id) const;
	bool HasCharacter() const;
	bool CanAddCharacter() const;
	FText GetActiveName() const;

	void OpenForm();
	void AskReset();
	void AskErase();
	void ResetCharacter();
	void EraseCharacter();

	/** Affiche une pop-up à la place de la page ; ClosePopup y revient et la remet à jour. */
	void OpenPopup(const TSharedRef<SWidget>& Content, EHorizontalAlignment Alignment);
	void ClosePopup();

	TWeakObjectPtr<UIkkiCharacterRoster> Roster;
	TWeakObjectPtr<UIkkiLookCatalog> Looks;
	FIkkiOnLookPicked OnShowLook;
	TSharedPtr<SWidget> Home;
	TSharedPtr<SBox> Popup;
	TSharedPtr<SVerticalBox> CharacterList;
};
