#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;

DECLARE_DELEGATE_OneParam(FIkkiOnTabSelected, int32 /*Index*/);
class SWidgetSwitcher;

/** Onglets à la charte : une rangée de boutons, une page visible à la fois. Réutilisable (réglages, hub...). */
class PROJECTIKKI_API SIkkiTabs : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiTabs) {}
		/** Appelé quand un onglet s'ouvre (clic ou Select). */
		SLATE_EVENT(FIkkiOnTabSelected, OnTabSelected)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Ajoute un onglet ; le premier ajouté est ouvert. */
	void AddTab(const FText& Label, const TSharedRef<SWidget>& Content);

	/** Ouvre un onglet. */
	void Select(int32 Index);
	int32 GetActiveIndex() const;

private:
	bool IsActive(int32 Index) const;

	FIkkiOnTabSelected OnTabSelected;
	TSharedPtr<SHorizontalBox> TabBar;
	TSharedPtr<SWidgetSwitcher> Pages;
	int32 TabCount = 0;
};
