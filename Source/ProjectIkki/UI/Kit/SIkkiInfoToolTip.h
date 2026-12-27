#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SToolTip.h"

class SBox;

/** Donne la fiche à montrer au moment du survol ; non remplie = pas de fiche (case vide). */
DECLARE_DELEGATE_RetVal(TOptional<FIkkiInfoCard>, FIkkiOnMakeInfo);

/** Bulle d'aide qui montre une fiche (SIkkiInfoCard). Son contenu n'est fabriqué qu'à l'ouverture, et refait s'il change sous la souris. */
class PROJECTIKKI_API SIkkiInfoToolTip : public SToolTip
{
public:
	SLATE_BEGIN_ARGS(SIkkiInfoToolTip) {}
		SLATE_EVENT(FIkkiOnMakeInfo, OnMakeInfo)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** La bulle prête à poser sur un widget (argument ToolTip). */
	static TSharedPtr<IToolTip> Make(const FIkkiOnMakeInfo& OnMakeInfo);

	virtual bool IsEmpty() const override;
	virtual void OnOpening() override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	TOptional<FIkkiInfoCard> MakeInfo() const;
	/** Refait la fiche si elle n'est plus la bonne. */
	void Refresh();

	FIkkiOnMakeInfo OnMakeInfo;
	TSharedPtr<SBox> Content;
	FString ShownKey;
};
