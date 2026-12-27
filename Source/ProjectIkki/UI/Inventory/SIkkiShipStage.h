#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;
struct FIkkiItemDefinition;

/** L'avion piloté en grand, son nom et le niveau du pilote, avec un trait lumineux vers chacune des quatre pièces posées autour. */
class PROJECTIKKI_API SIkkiShipStage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipStage) : _GameInstance(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** Taille de la scène : deux cartes de pièce de haut de chaque côté. */
	static constexpr float Width = 520.f;
	static constexpr float Height = 400.f;

private:
	const FIkkiItemDefinition* GetShip() const;
	FText DescribeShip() const;
	FText DescribePilot() const;

	TWeakObjectPtr<UGameInstance> GameInstance;
};
