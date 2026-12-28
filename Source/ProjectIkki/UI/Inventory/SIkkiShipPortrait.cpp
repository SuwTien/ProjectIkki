#include "UI/Inventory/SIkkiShipPortrait.h"

#include "Data/IkkiItemDefinition.h"
#include "Rendering/DrawElements.h"
#include "UI/Kit/IkkiIconLibrary.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"

void SIkkiShipPortrait::Construct(const FArguments& InArgs)
{
	Ship = InArgs._Ship;
	ChildSlot
	[
		SNew(SBox).WidthOverride(InArgs._Size).HeightOverride(InArgs._Size)
		[
			SNew(SImage)
			.Image_Lambda([this]() { const FIkkiItemDefinition* Shown = Ship.Get(); return Shown ? IkkiIconLibrary::FindLargeBrush(Shown->Icon) : nullptr; })
			.ColorAndOpacity_Lambda([this]() { const FIkkiItemDefinition* Shown = Ship.Get(); return FSlateColor(Shown ? Shown->Tint : FLinearColor::White); })
		]
	];
}

int32 SIkkiShipPortrait::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// Socle lumineux, derrière l'avion ; ses tailles sont des parts du côté de l'image.
	const FVector2f Size(AllottedGeometry.GetLocalSize());
	const FVector2f Base(Size.X * 0.5f, Size.Y * 0.86f);
	auto DrawRing = [&](const FVector2f& Radius, float Opacity, float Thickness)
	{
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), MakeEllipse(Base, Radius * Size.X, 48),
			ESlateDrawEffect::None, IkkiUiStyle::Line().CopyWithNewOpacity(Opacity), true, Thickness);
	};
	DrawRing(FVector2f(0.576f, 0.121f), 0.7f, 2.f);
	DrawRing(FVector2f(0.455f, 0.091f), 0.35f, 1.f);
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 1, InWidgetStyle, bParentEnabled);
}

TArray<FVector2f> SIkkiShipPortrait::MakeEllipse(const FVector2f& Center, const FVector2f& Radius, int32 Steps)
{
	TArray<FVector2f> Points;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Angle = UE_TWO_PI * Step / Steps;
		Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
	}
	return Points;
}
