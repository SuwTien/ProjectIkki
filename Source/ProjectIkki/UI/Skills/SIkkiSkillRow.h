#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/**
 * Une ligne de l'onglet Compétences : la case (à glisser sur la barre si achetée, grisée sinon), le rang débloqué,
 * le rang suivant (prix, niveau du pilote requis) et, au hangar, le bouton pour l'acheter.
 */
class PROJECTIKKI_API SIkkiSkillRow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillRow) : _GameInstance(nullptr), _Class(0), _AtHangar(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_ARGUMENT(TCHAR, Class)
		SLATE_ARGUMENT(FName, SkillId)
		/** Au hangar : on peut acheter. */
		SLATE_ARGUMENT(bool, AtHangar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FString DescribeRank() const;
	void Buy();

	TWeakObjectPtr<UGameInstance> GameInstance;
	TCHAR Class = 0;
	FName SkillId;
	/** Dernier refus d'achat, effacé au clic suivant. */
	FString Feedback;
};
