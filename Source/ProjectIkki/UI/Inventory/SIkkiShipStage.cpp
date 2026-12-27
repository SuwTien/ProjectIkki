#include "UI/Inventory/SIkkiShipStage.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Progression/IkkiProgression.h"
#include "Rendering/DrawElements.h"
#include "UI/Inventory/SIkkiShipsPage.h"
#include "UI/Kit/IkkiIconLibrary.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Côté de l'image de l'avion, posée au bas de la scène. */
	constexpr float StageShipSize = 330.f;
	/** Avant de partir vers l'avion, le trait sort tout droit de la carte. */
	constexpr float StageLineStart = 24.f;
	constexpr float StageDotRadius = 5.f;

	/** Un trait : le côté et la hauteur (part de la scène) de sa carte, et le point visé sur l'image de l'avion (0 à 1). */
	struct FStageLine
	{
		bool bRight;
		float CardY;
		FVector2f Target;
	};
	// Les avions sont tous photographiés sous le même angle : ces points tombent sur le fuselage de chacun.
	const FStageLine StageLines[] = {
		{ false, 0.24f, FVector2f(0.34f, 0.40f) }, // moteur, à l'arrière
		{ false, 0.76f, FVector2f(0.42f, 0.58f) }, // missile
		{ true, 0.24f, FVector2f(0.58f, 0.48f) },  // canon
		{ true, 0.76f, FVector2f(0.76f, 0.66f) },  // électronique, vers le nez
	};

	TArray<FVector2f> MakeStageEllipse(const FVector2f& Center, const FVector2f& Radius, int32 Steps)
	{
		TArray<FVector2f> Points;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		return Points;
	}
}

void SIkkiShipStage::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	ChildSlot
	[
		SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom)
			[
				SNew(SBox).WidthOverride(StageShipSize).HeightOverride(StageShipSize)
				[
					SNew(SImage)
					.Image_Lambda([this]() { const FIkkiItemDefinition* Ship = GetShip(); return Ship ? IkkiIconLibrary::FindLargeBrush(Ship->Icon) : nullptr; })
					.ColorAndOpacity_Lambda([this]() { const FIkkiItemDefinition* Ship = GetShip(); return FSlateColor(Ship ? Ship->Tint : FLinearColor::White); })
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Text(this, &SIkkiShipStage::DescribeShip).Font(IkkiUiStyle::HeadingFont()).ColorAndOpacity(IkkiUiStyle::Accent())
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Text(this, &SIkkiShipStage::DescribePilot).Font(IkkiUiStyle::BodyFont()).ColorAndOpacity(IkkiUiStyle::Pilot())
				]
			]
		]
	];
}

int32 SIkkiShipStage::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size(AllottedGeometry.GetLocalSize());
	auto DrawLine = [&](int32 Layer, const TArray<FVector2f>& Points, float Opacity, float Thickness)
	{
		FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None,
			IkkiUiStyle::Line().CopyWithNewOpacity(Opacity), true, Thickness);
	};

	// Socle lumineux, derrière l'avion.
	const FVector2f Base(Size.X * 0.5f, Size.Y - StageShipSize * 0.14f);
	DrawLine(LayerId, MakeStageEllipse(Base, FVector2f(190.f, 40.f), 48), 0.7f, 2.f);
	DrawLine(LayerId, MakeStageEllipse(Base, FVector2f(150.f, 30.f), 48), 0.35f, 1.f);

	const int32 ShipLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 1, InWidgetStyle, bParentEnabled);

	const FVector2f ShipCorner((Size.X - StageShipSize) * 0.5f, Size.Y - StageShipSize);
	for (const FStageLine& Line : StageLines)
	{
		const FVector2f Start(Line.bRight ? Size.X : 0.f, Size.Y * Line.CardY);
		const FVector2f Bend(Line.bRight ? Start.X - StageLineStart : StageLineStart, Start.Y);
		const FVector2f End = ShipCorner + Line.Target * StageShipSize;
		DrawLine(ShipLayer + 1, { Start, Bend, End }, 0.6f, 2.f);
		DrawLine(ShipLayer + 1, MakeStageEllipse(End, FVector2f(StageDotRadius, StageDotRadius), 12), 1.f, 2.f);
	}
	return ShipLayer + 1;
}

const FIkkiItemDefinition* SIkkiShipStage::GetShip() const
{
	const UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	return Inventory ? Inventory->GetItem({ EIkkiSlotPlace::Equipment, static_cast<int32>(EIkkiItemType::Ship) }) : nullptr;
}

FText SIkkiShipStage::DescribeShip() const
{
	const FIkkiItemDefinition* Ship = GetShip();
	if (!Ship)
	{
		return FText::GetEmpty();
	}
	const UIkkiInventory* Inventory = GameInstance->GetSubsystem<UIkkiInventory>();
	return FText::FromString(FString::Printf(TEXT("%s %s"),
		*SIkkiShipsPage::MakeShipName(*Inventory, Inventory->GetCurrentShipIndex(), *Ship), *IkkiLevelText::Make(Ship->Level)));
}

FText SIkkiShipStage::DescribePilot() const
{
	const UIkkiProgression* Progression = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgression>() : nullptr;
	return Progression ? FText::FromString(TEXT("Pilote ") + IkkiLevelText::Make(Progression->GetLevel())) : FText::GetEmpty();
}
