#include "UI/Kit/SIkkiIcon.h"

#include "UI/Kit/IkkiIconLibrary.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Fond derrière une image : la couleur de la ligne, très assombrie. */
	constexpr float IconBackgroundDim = 0.22f;
	/** Marge autour de l'image, en part de la taille. */
	constexpr float IconImageMargin = 0.08f;
	constexpr int32 IconSmallFontSize = 9;
}

void SIkkiIcon::Construct(const FArguments& InArgs)
{
	Color = InArgs._Color;
	IconName = InArgs._IconName;
	FSlateFontInfo SmallFont = IkkiUiStyle::BodyFont();
	SmallFont.Size = IconSmallFontSize;
	SmallFont.OutlineSettings.OutlineSize = 1;

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(InArgs._Size)
		.HeightOverride(InArgs._Size)
		[
			SNew(SOverlay)
			// Fond : couleur pleine (initiales) ou assombrie (image).
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(IkkiUiStyle::SolidBrush())
				.BorderBackgroundColor_Lambda([this]()
				{
					const FLinearColor Base = Color.Get().GetSpecifiedColor();
					return FSlateColor(HasImage() ? FLinearColor(Base.R * IconBackgroundDim, Base.G * IconBackgroundDim, Base.B * IconBackgroundDim, FMath::Max(Base.A, 0.8f)) : Base);
				})
			]
			+ SOverlay::Slot().Padding(InArgs._Size * IconImageMargin)
			[
				SNew(SImage)
				.Image_Lambda([this]() { return GetImage(); })
				.ColorAndOpacity(this, &SIkkiIcon::GetImageColor)
				.Visibility_Lambda([this]() { return HasImage() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(InArgs._ShortName)
				.Font(IkkiUiStyle::ButtonFont())
				.ColorAndOpacity(FLinearColor::Black)
				.Visibility_Lambda([this]() { return HasImage() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			]
			// Avec une image : les lettres restent, en petit en haut à droite (la touche est en haut à gauche).
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 1.f, 3.f, 0.f)
			[
				SNew(STextBlock)
				.Text(InArgs._ShortName)
				.Font(SmallFont)
				.ColorAndOpacity(FLinearColor::White)
				.Visibility_Lambda([this]() { return HasImage() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			// Petit texte en bas (niveau, quantité), lisible sur tout fond.
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 1.f)
			[
				SNew(STextBlock).Text(InArgs._BottomText).Font(SmallFont).ColorAndOpacity(FLinearColor::White)
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(3.f, 1.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(InArgs._TopLeftText).Font(SmallFont).ColorAndOpacity(FLinearColor::White)
			]
		]
	];
}

FText SIkkiIcon::MakeLevelText(int32 Level)
{
	return FText::FromString(FString::Printf(TEXT("LV.%d"), Level));
}

FSlateColor SIkkiIcon::GetImageColor() const
{
	const FSlateColor Tint = Color.Get();
	// Une photo garde ses couleurs ; seule la transparence de la case s'applique.
	return IkkiIconLibrary::IsColored(IconName.Get()) ? FSlateColor(FLinearColor(1.f, 1.f, 1.f, Tint.GetSpecifiedColor().A)) : Tint;
}

const FSlateBrush* SIkkiIcon::GetImage() const
{
	return IkkiIconLibrary::FindBrush(IconName.Get());
}
