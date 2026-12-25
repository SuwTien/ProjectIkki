#include "UI/Hud/IkkiHudPaint.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/SlateBrush.h"
#include "TextureResource.h"
#include "UI/Kit/IkkiUiStyle.h"

namespace
{
	/** Les verres du HUD laissent voir le ciel, plus que les menus. */
	constexpr float HudGlassOpacity = 0.6f;
	/** Halo autour du trait dans l'image du panneau : il déborde, pour que le trait tombe sur les bords demandés. */
	constexpr float HudPanelGlow = 8.f;
	constexpr float HudChipPadding = 16.f;
	constexpr int32 HudGaugeSteps = 10;

	/**
	 * Le Canvas refuse de dessiner un texte sans UFont, même quand la police de la charte (un fichier .ttf) est donnée.
	 * Celle-ci est vide : elle dit seulement « police dessinée à la volée », les lettres viennent de la charte.
	 */
	const UFont* GetHudRuntimeFont()
	{
		static UFont* Font = nullptr;
		if (!Font)
		{
			Font = NewObject<UFont>();
			Font->FontCacheType = EFontCacheType::Runtime;
			Font->AddToRoot();
		}
		return Font;
	}
}

FIkkiHudPaint::FIkkiHudPaint(UCanvas& InCanvas)
	: Canvas(InCanvas)
	, Scale(FMath::Max(InCanvas.ClipY / ScreenHeight, 0.1f))
{
}

float FIkkiHudPaint::GetScreenWidth() const
{
	return Canvas.ClipX / Scale;
}

FSlateFontInfo FIkkiHudPaint::Resize(FSlateFontInfo Font, float Size)
{
	Font.Size = Size;
	return Font;
}

FSlateFontInfo FIkkiHudPaint::ToScreen(FSlateFontInfo Font) const
{
	Font.Size = FMath::Max(6, FMath::RoundToInt(Font.Size * Scale));
	return Font;
}

FVector2D FIkkiHudPaint::Measure(const FString& Content, const FSlateFontInfo& Font) const
{
	return FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Content, ToScreen(Font))) / Scale;
}

void FIkkiHudPaint::Text(const FString& Content, const FVector2D& Position, const FSlateFontInfo& Font, const FLinearColor& Color, float Align) const
{
	if (Content.IsEmpty() || Color.A <= 0.f)
	{
		return;
	}
	const float Left = Align > 0.f ? Position.X - Measure(Content, Font).X * Align : Position.X;
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(Left * Scale), FMath::RoundToFloat(Position.Y * Scale)), FText::FromString(Content), ToScreen(Font), Color);
	Item.Font = GetHudRuntimeFont();
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f * Color.A));
	Canvas.DrawItem(Item);
}

void FIkkiHudPaint::Rect(const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color) const
{
	FCanvasTileItem Item(Position * Scale, Size * Scale, Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas.DrawItem(Item);
}

void FIkkiHudPaint::Image(UTexture2D* Texture, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color,
	const FVector2D& ImageStart, const FVector2D& ImageEnd) const
{
	if (Texture && Texture->GetResource())
	{
		FCanvasTileItem Item(Position * Scale, Texture->GetResource(), Size * Scale, ImageStart, ImageEnd, Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas.DrawItem(Item);
	}
}

void FIkkiHudPaint::Box(const FSlateBrush& Brush, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color) const
{
	UTexture2D* Texture = Cast<UTexture2D>(Brush.GetResourceObject());
	if (!Texture || !Texture->GetResource())
	{
		Rect(Position, Size, Color * FLinearColor(1.f, 1.f, 1.f, 0.5f)); // Image absente : rectangle simple.
		return;
	}

	// Neuf morceaux : quatre coins à leur taille, bords et milieu étirés. Arrondis au pixel pour qu'ils se touchent.
	const float Margin = Brush.Margin.Left;
	const float Corner = FMath::Min3(static_cast<float>(Texture->GetSizeX()) * Margin, static_cast<float>(Size.X) * 0.5f, static_cast<float>(Size.Y) * 0.5f);
	const float ColumnEdges[4] = { 0.f, Corner, static_cast<float>(Size.X) - Corner, static_cast<float>(Size.X) };
	const float RowEdges[4] = { 0.f, Corner, static_cast<float>(Size.Y) - Corner, static_cast<float>(Size.Y) };
	const float ImageEdges[4] = { 0.f, Margin, 1.f - Margin, 1.f };
	for (int32 Row = 0; Row < 3; ++Row)
	{
		for (int32 Column = 0; Column < 3; ++Column)
		{
			const FVector2D Start(FMath::RoundToFloat((Position.X + ColumnEdges[Column]) * Scale), FMath::RoundToFloat((Position.Y + RowEdges[Row]) * Scale));
			const FVector2D End(FMath::RoundToFloat((Position.X + ColumnEdges[Column + 1]) * Scale), FMath::RoundToFloat((Position.Y + RowEdges[Row + 1]) * Scale));
			if (End.X <= Start.X || End.Y <= Start.Y)
			{
				continue;
			}
			FCanvasTileItem Item(Start, Texture->GetResource(), End - Start,
				FVector2D(ImageEdges[Column], ImageEdges[Row]), FVector2D(ImageEdges[Column + 1], ImageEdges[Row + 1]), Color);
			Item.BlendMode = SE_BLEND_Translucent;
			Canvas.DrawItem(Item);
		}
	}
}

void FIkkiHudPaint::Panel(const FVector2D& Position, const FVector2D& Size, const FLinearColor& LineColor) const
{
	const FVector2D Glow(HudPanelGlow, HudPanelGlow);
	Box(*IkkiUiStyle::PanelBrush(), Position - Glow, Size + Glow * 2.f, IkkiUiStyle::Panel().CopyWithNewOpacity(HudGlassOpacity));
	Box(*IkkiUiStyle::PanelLineBrush(), Position - Glow, Size + Glow * 2.f, LineColor);
}

void FIkkiHudPaint::Frame(const FVector2D& Position, const FVector2D& Size, const FLinearColor& FillColor, const FLinearColor& LineColor) const
{
	Box(*IkkiUiStyle::ButtonBrush(), Position, Size, FillColor);
	Box(*IkkiUiStyle::ButtonLineBrush(), Position, Size, LineColor);
}

void FIkkiHudPaint::Chip(const FString& Content, const FVector2D& Position, const FLinearColor& Color, float Align) const
{
	if (Content.IsEmpty())
	{
		return;
	}
	const FSlateFontInfo Font = IkkiUiStyle::BodyFont();
	const FVector2D TextSize = Measure(Content, Font);
	const FVector2D Size(TextSize.X + HudChipPadding * 2.f, ChipHeight);
	const FVector2D Corner(Position.X - Size.X * Align, Position.Y);
	Frame(Corner, Size, IkkiUiStyle::Panel().CopyWithNewOpacity(HudGlassOpacity), Color.CopyWithNewOpacity(0.6f * Color.A));
	Text(Content, Corner + FVector2D(HudChipPadding, (Size.Y - TextSize.Y) * 0.5f), Font, Color);
}

void FIkkiHudPaint::Gauge(const FVector2D& Position, const FVector2D& Size, float Ratio, const FLinearColor& Color) const
{
	const bool bUpward = Size.Y > Size.X;
	const float Length = bUpward ? Size.Y : Size.X;
	const float Thickness = bUpward ? Size.X : Size.Y;
	const float Filled = Length * FMath::Clamp(Ratio, 0.f, 1.f);
	// Une tranche de la jauge, de Start à End dans sa longueur, sur une part de son épaisseur.
	const auto DrawSlice = [&](float Start, float End, float ThicknessPart, const FLinearColor& SliceColor)
	{
		if (bUpward)
		{
			Rect(Position + FVector2D(0.f, Length - End), FVector2D(Thickness * ThicknessPart, End - Start), SliceColor);
		}
		else
		{
			Rect(Position + FVector2D(Start, 0.f), FVector2D(End - Start, Thickness * ThicknessPart), SliceColor);
		}
	};

	DrawSlice(0.f, Length, 1.f, IkkiUiStyle::Card().CopyWithNewOpacity(0.7f));
	if (Filled > 0.f)
	{
		DrawSlice(0.f, Filled, 1.f, Color.CopyWithNewOpacity(0.85f * Color.A));
		// Reflet sur un bord, et bout lumineux.
		DrawSlice(0.f, Filled, 0.35f, FLinearColor(1.f, 1.f, 1.f, 0.18f * Color.A));
		DrawSlice(FMath::Max(0.f, Filled - 3.f), Filled, 1.f, FLinearColor(1.f, 1.f, 1.f, 0.8f * Color.A));
	}
	for (int32 Step = 1; Step < HudGaugeSteps; ++Step)
	{
		const float Mark = Length * Step / HudGaugeSteps;
		DrawSlice(Mark - 1.f, Mark + 1.f, 1.f, IkkiUiStyle::Background().CopyWithNewOpacity(0.7f));
	}
}
