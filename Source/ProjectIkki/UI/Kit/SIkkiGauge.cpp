#include "UI/Kit/SIkkiGauge.h"

#include "Styling/SlateTypes.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"

namespace
{
	const FProgressBarStyle& GetGaugeStyle()
	{
		static const FProgressBarStyle Style = []()
		{
			FSlateBrush Background = *IkkiUiStyle::SolidBrush();
			Background.TintColor = FSlateColor(IkkiUiStyle::Card());
			return FProgressBarStyle()
				.SetBackgroundImage(Background)
				.SetFillImage(*IkkiUiStyle::SolidBrush())
				.SetMarqueeImage(*IkkiUiStyle::SolidBrush());
		}();
		return Style;
	}
}

void SIkkiGauge::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SBox).HeightOverride(InArgs._Height)
		[
			SNew(SProgressBar)
			.Style(&GetGaugeStyle())
			.FillColorAndOpacity(FSlateColor(InArgs._Color))
			.Percent_Lambda([Ratio = InArgs._Ratio]() -> TOptional<float> { return Ratio.Get(); })
		]
	];
}
