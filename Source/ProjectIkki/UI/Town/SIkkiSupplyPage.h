#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSupply.h"
#include "Supply/IkkiAircraftCondition.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;

/**
 * Page de ravitaillement : une ligne par élément (vie, bouclier, Flux, balles, missiles) avec sa jauge, son prix et un
 * bouton, et « Tout racheter » en bas. Affichée à l'arrivée en ville, chez le marchand, et plus tard sur les pads des maps.
 */
class PROJECTIKKI_API SIkkiSupplyPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSupplyPage) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeRow(EIkkiSupply Supply);
	/** Combien il en reste : « 1240 / 2000 » si la taille est connue, sinon en %. */
	FText GetAmountText(EIkkiSupply Supply) const;
	void Buy(EIkkiSupply Supply);
	void BuyAll();
	void ShowResult(UIkkiAircraftCondition::EBuyResult Result);

	TWeakObjectPtr<UGameInstance> GameInstance;
	TWeakObjectPtr<UIkkiAircraftCondition> Condition;
	FString LastResult;
};
