#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class UIkkiCharacterRoster;
class UIkkiLookCatalog;

DECLARE_DELEGATE_OneParam(FIkkiOnLookPicked, FName);

/** Pop-up « Nouveau personnage » : son nom et son apparence, dans la liste de Personnages.csv. Le choix est définitif. */
class PROJECTIKKI_API SIkkiCharacterForm : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiCharacterForm) : _Roster(nullptr), _Looks(nullptr) {}
		SLATE_ARGUMENT(UIkkiCharacterRoster*, Roster)
		SLATE_ARGUMENT(UIkkiLookCatalog*, Looks)
		/** Apparence cliquée : à montrer dans le décor. */
		SLATE_EVENT(FIkkiOnLookPicked, OnLookPicked)
		SLATE_EVENT(FSimpleDelegate, OnCreated)
		SLATE_EVENT(FSimpleDelegate, OnCancel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	FName GetPickedLook() const { return PickedLook; }

private:
	TSharedRef<SWidget> MakeLookList(const UIkkiLookCatalog* Looks);
	void PickLook(FName LookId);
	bool IsPicked(FName LookId) const { return PickedLook == LookId; }
	FText GetNameError() const;
	bool CanCreate() const;
	void Create();

	TWeakObjectPtr<UIkkiCharacterRoster> Roster;
	FIkkiOnLookPicked OnLookPicked;
	FSimpleDelegate OnCreated;
	TSharedPtr<SEditableTextBox> NameBox;
	FName PickedLook;
};
