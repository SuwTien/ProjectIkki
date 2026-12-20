#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;
class SWidgetSwitcher;

/** Onglets à la charte : une rangée de boutons, une page visible à la fois. Réutilisable (réglages, hub...). */
class PROJECTIKKI_API SIkkiTabs : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiTabs) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Ajoute un onglet ; le premier ajouté est ouvert. */
	void AddTab(const FText& Label, const TSharedRef<SWidget>& Content);

private:
	void Select(int32 Index);
	bool IsActive(int32 Index) const;

	TSharedPtr<SHorizontalBox> TabBar;
	TSharedPtr<SWidgetSwitcher> Pages;
	int32 TabCount = 0;
};
