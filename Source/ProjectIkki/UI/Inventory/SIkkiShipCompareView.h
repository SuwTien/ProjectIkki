#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UGameInstance;

/**
 * Les stats d'un vaisseau (Data/Fiches.csv) en barres, comparées à celui qu'on pilote : la barre va jusqu'au meilleur
 * vaisseau du jeu, et l'écart avec le nôtre est en vert ou en rouge, sur la barre et en chiffres.
 */
class PROJECTIKKI_API SIkkiShipCompareView : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipCompareView) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void Show(FName ShipId);

private:
	TWeakObjectPtr<UGameInstance> GameInstance;
	FText CaptionText;
	TSharedPtr<SVerticalBox> RowsBox;
};
