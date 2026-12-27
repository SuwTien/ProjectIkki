#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/**
 * Fiche d'un vaisseau (Data/Fiches.csv), à la boutique et au hangar : pour chaque stat, sa valeur sans aucun point
 * et combien il multiplie les points du pilote ; puis le vol, la recharge du Flux et le bonus de soin.
 */
class PROJECTIKKI_API SIkkiShipSheetView : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipSheetView) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_ARGUMENT(FName, ShipId)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Les lignes de la fiche, en-tête comprise ; servent aussi à la fiche au survol (IkkiItemInfo). */
	static TArray<FIkkiInfoLine> MakeLines(const UGameInstance* GameInstance, FName ShipId);
};
