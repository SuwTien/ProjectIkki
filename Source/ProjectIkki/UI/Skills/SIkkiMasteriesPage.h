#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;
struct FIkkiMasteryDefinition;

/**
 * Onglet Maîtrises de la fenêtre de l'avion : les niveaux gagnés à l'usage (UIkkiMasteries), leur barre d'avancée et ce qui
 * les fait monter. Celles qui ne servent pas à l'avion piloté sont éteintes. Ce qu'elles apportent est dans la fiche au survol (IkkiMasteryInfo).
 */
class PROJECTIKKI_API SIkkiMasteriesPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiMasteriesPage) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeRow(const FIkkiMasteryDefinition& Mastery) const;
	FText GetLevelText(FName MasteryId) const;
	float GetProgress(FName MasteryId) const;
	TOptional<FIkkiInfoCard> MakeInfo(FName MasteryId) const;
	/** Vrai si l'avion piloté peut s'en servir. */
	bool FitsShip(const FString& Classes) const;

	TWeakObjectPtr<UGameInstance> GameInstance;
};
