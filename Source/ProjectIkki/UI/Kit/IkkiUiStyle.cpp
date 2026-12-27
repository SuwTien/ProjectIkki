#include "UI/Kit/IkkiUiStyle.h"

#include "Brushes/SlateColorBrush.h"
#include "Core/IkkiCsv.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "UI/Kit/IkkiIconLibrary.h"

namespace
{
	FLinearColor MakeUiColor(const TCHAR* Hex, float Alpha = 1.f)
	{
		return FLinearColor::FromSRGBColor(FColor::FromHex(Hex)).CopyWithNewOpacity(Alpha);
	}

	FSlateFontInfo MakeUiFont(const TCHAR* Weight, float Size)
	{
		static TMap<FString, TSharedPtr<const FCompositeFont>> Fonts;
		TSharedPtr<const FCompositeFont>& Font = Fonts.FindOrAdd(Weight);
		if (!Font.IsValid())
		{
			const FString File = IkkiCsv::GetDataPath(FString::Printf(TEXT("Interface/ChakraPetch-%s.ttf"), Weight));
			Font = MakeShared<FStandaloneCompositeFont>(NAME_None, File, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		}
		return FSlateFontInfo(Font, Size);
	}

	/** Image de Data/Interface étirée sans déformer ses coins (Margin = part de l'image prise par chaque coin). */
	FSlateBrush MakeUiBoxBrush(const TCHAR* Name, float Margin)
	{
		FSlateBrush Brush = *IkkiUiStyle::SolidBrush();
		if (UTexture2D* Texture = IkkiIconLibrary::LoadDataTexture(FString::Printf(TEXT("Interface/%s.png"), Name)))
		{
			Brush = FSlateBrush();
			Brush.SetResourceObject(Texture);
			Brush.ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.Margin = FMargin(Margin);
		}
		return Brush;
	}
}

FLinearColor IkkiUiStyle::Background() { return MakeUiColor(TEXT("021318"), 0.35f); }
FLinearColor IkkiUiStyle::Panel() { return MakeUiColor(TEXT("04242B"), 0.92f); }
FLinearColor IkkiUiStyle::Line() { return MakeUiColor(TEXT("4FE0D2")); }
FLinearColor IkkiUiStyle::Card() { return MakeUiColor(TEXT("0A3A42")); }
FLinearColor IkkiUiStyle::CardSelected() { return MakeUiColor(TEXT("12626A")); }
FLinearColor IkkiUiStyle::Accent() { return MakeUiColor(TEXT("8FFCEC")); }
FLinearColor IkkiUiStyle::Action() { return MakeUiColor(TEXT("FF6F61")); }
FLinearColor IkkiUiStyle::ActionText() { return MakeUiColor(TEXT("2A0705")); }
FLinearColor IkkiUiStyle::Text() { return MakeUiColor(TEXT("E6FFFB")); }
FLinearColor IkkiUiStyle::TextDim() { return MakeUiColor(TEXT("9FD3D0")); }
FLinearColor IkkiUiStyle::Pilot() { return MakeUiColor(TEXT("8EC5FF")); }
FLinearColor IkkiUiStyle::Gain() { return MakeUiColor(TEXT("7CF29A")); }
FLinearColor IkkiUiStyle::Loss() { return MakeUiColor(TEXT("FF9A90")); }

FSlateFontInfo IkkiUiStyle::TitleFont() { return MakeUiFont(TEXT("Bold"), 34.f); }
FSlateFontInfo IkkiUiStyle::HeadingFont() { return MakeUiFont(TEXT("Bold"), 22.f); }
FSlateFontInfo IkkiUiStyle::ButtonFont() { return MakeUiFont(TEXT("Bold"), 17.f); }
FSlateFontInfo IkkiUiStyle::BodyFont() { return MakeUiFont(TEXT("SemiBold"), 15.f); }
FSlateFontInfo IkkiUiStyle::SmallFont() { return MakeUiFont(TEXT("SemiBold"), 12.f); }

const FSlateBrush* IkkiUiStyle::SolidBrush()
{
	static const FSlateColorBrush Brush(FLinearColor::White);
	return &Brush;
}

const FSlateBrush* IkkiUiStyle::PanelBrush()
{
	static const FSlateBrush Brush = MakeUiBoxBrush(TEXT("panneau"), 0.35f);
	return &Brush;
}

const FSlateBrush* IkkiUiStyle::PanelLineBrush()
{
	static const FSlateBrush Brush = MakeUiBoxBrush(TEXT("panneau_trait"), 0.35f);
	return &Brush;
}

const FSlateBrush* IkkiUiStyle::ButtonBrush()
{
	static const FSlateBrush Brush = MakeUiBoxBrush(TEXT("bouton"), 0.3f);
	return &Brush;
}

const FSlateBrush* IkkiUiStyle::ButtonLineBrush()
{
	static const FSlateBrush Brush = MakeUiBoxBrush(TEXT("bouton_trait"), 0.3f);
	return &Brush;
}
