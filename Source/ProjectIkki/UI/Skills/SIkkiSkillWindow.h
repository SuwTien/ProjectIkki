#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/** Fenêtre des compétences (touche K) : celles de la classe en haut, la barre de raccourcis 1 à 0 en bas. */
class PROJECTIKKI_API SIkkiSkillWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillWindow) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeSkillList(UGameInstance* GameInstance, TCHAR Class) const;
	TSharedRef<SWidget> MakeBar(UGameInstance* GameInstance, TCHAR Class) const;
};
