#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Un avion, un objet ou une compétence en grand sur son socle lumineux : fenêtre Mon avion, boutiques et hangar. */
class PROJECTIKKI_API SIkkiItemPortrait : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiItemPortrait) : _Color(FLinearColor::White), _PhotoTint(FLinearColor::White), _Size(330.f) {}
		/** Image de Data/Icones. Une photo d'avion garde ses couleurs, à la teinte PhotoTint près ; une icône blanche prend Color. */
		SLATE_ATTRIBUTE(FName, IconName)
		SLATE_ATTRIBUTE(FLinearColor, Color)
		SLATE_ATTRIBUTE(FLinearColor, PhotoTint)
		/** Côté de l'image ; le socle dépasse un peu sur les côtés. */
		SLATE_ARGUMENT(float, Size)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** Points d'une ellipse fermée, à relier par des traits. */
	static TArray<FVector2f> MakeEllipse(const FVector2f& Center, const FVector2f& Radius, int32 Steps);
};
