#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_OneParam(FIkkiOnWarpChosen, int32 /*Zone*/);

class UGameInstance;

/**
 * Page du warp shop : les maps que la ville dessert (colonne Ville de Data/Zones.csv), un bouton chacune.
 * Une map que le personnage n'a pas encore débloquée est affichée, mais éteinte.
 */
class PROJECTIKKI_API SIkkiWarpPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiWarpPage) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_EVENT(FIkkiOnWarpChosen, OnChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
