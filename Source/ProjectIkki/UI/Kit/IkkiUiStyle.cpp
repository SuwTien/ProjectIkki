#include "UI/Kit/IkkiUiStyle.h"

#include "Brushes/SlateColorBrush.h"
#include "Styling/CoreStyle.h"

FLinearColor IkkiUiStyle::Background() { return FLinearColor(0.f, 0.01f, 0.03f, 0.35f); }
FLinearColor IkkiUiStyle::Panel() { return FLinearColor(0.02f, 0.04f, 0.08f, 0.85f); }
FLinearColor IkkiUiStyle::Accent() { return FLinearColor(1.f, 0.45f, 0.08f); }
FLinearColor IkkiUiStyle::Text() { return FLinearColor(0.95f, 0.95f, 0.95f); }
FLinearColor IkkiUiStyle::TextDim() { return FLinearColor(0.6f, 0.65f, 0.7f); }

FSlateFontInfo IkkiUiStyle::TitleFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 36); }
FSlateFontInfo IkkiUiStyle::ButtonFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 18); }
FSlateFontInfo IkkiUiStyle::BodyFont() { return FCoreStyle::GetDefaultFontStyle("Regular", 16); }

const FSlateBrush* IkkiUiStyle::SolidBrush()
{
	static const FSlateColorBrush Brush(FLinearColor::White);
	return &Brush;
}
