#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Jauge unie à la charte (IkkiUiStyle) : une couleur qui remplit une barre, relue à chaque image. */
class PROJECTIKKI_API SIkkiGauge : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiGauge) : _Color(FLinearColor::White), _Ratio(0.f), _Height(12.f) {}
		SLATE_ARGUMENT(FLinearColor, Color)
		/** Part remplie, de 0 à 1. */
		SLATE_ATTRIBUTE(float, Ratio)
		SLATE_ARGUMENT(float, Height)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
