#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AIkkiPlayerState;
class SEditableTextBox;
class SHorizontalBox;
class SVerticalBox;
class UIkkiFormationComponent;
struct FIkkiFormation;

/**
 * Fenêtre Formation (touche F), en ville et en vol.
 * Sans formation : en créer une (mot de passe facultatif), ou rejoindre une de celles de la partie.
 * Avec : ses membres, et pour le chef inviter, exclure, nommer un autre chef.
 * Les listes se refont dès que quelque chose change.
 */
class PROJECTIKKI_API SIkkiFormationWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiFormationWindow) {}
		SLATE_ARGUMENT(UIkkiFormationComponent*, Formation)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Pendant qu'on écrit le mot de passe, les lettres ne doivent pas déclencher les touches du jeu. */
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	EActiveTimerReturnType RefreshIfChanged(double InCurrentTime, float InDeltaTime);
	/** Résumé de tout ce que la fenêtre affiche : les listes ne sont refaites que s'il change. */
	FString DescribeState() const;
	void Rebuild();
	void AddOtherFormations(const TArray<FIkkiFormation>& Formations);
	void AddMembers(const FIkkiFormation& Mine, const AIkkiPlayerState& Player);
	void AddInvitations(const AIkkiPlayerState& Player);

	void AddTitle(const FString& Text);
	TSharedRef<SHorizontalBox> AddRow(const FString& Text);
	/** Bouton au bout d'une ligne, qui demande une action sur ce joueur. */
	void AddPlayerButton(const TSharedRef<SHorizontalBox>& Row, const TCHAR* Label, AIkkiPlayerState* Target,
		void (UIkkiFormationComponent::*Action)(AIkkiPlayerState*));

	void Create();
	void Join(int32 FormationId);
	void Leave();
	FString GetPassword() const;
	FText GetMessage() const;
	bool HasFormation() const;
	EVisibility GetCreateVisibility() const;
	EVisibility GetLeaveVisibility() const;

	TWeakObjectPtr<UIkkiFormationComponent> Component;
	TSharedPtr<SVerticalBox> Lists;
	TSharedPtr<SEditableTextBox> PasswordBox;
	FString ShownState;
};
