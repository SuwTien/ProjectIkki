#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

class UCanvas;
class UTexture2D;
struct FSlateBrush;

/**
 * Pinceau du HUD : textes, verres, jauges et étiquettes au style Hologramme (IkkiUiStyle), sur le Canvas.
 * Toutes les positions et tailles sont données pour un écran de 1080 lignes, et suivent la hauteur du vrai écran.
 */
class PROJECTIKKI_API FIkkiHudPaint
{
public:
	static constexpr float ScreenHeight = 1080.f;
	/** Marge entre les panneaux et le bord de l'écran. */
	static constexpr float ScreenMargin = 32.f;
	/** Hauteur d'une étiquette (Chip). */
	static constexpr float ChipHeight = 38.f;

	explicit FIkkiHudPaint(UCanvas& InCanvas);

	/** Pixels du vrai écran pour une unité du HUD. */
	float GetScale() const { return Scale; }
	/** Largeur de l'écran, en unités du HUD (dépend de sa forme). */
	float GetScreenWidth() const;
	FVector2D Measure(const FString& Content, const FSlateFontInfo& Font) const;

	/** Position : haut du texte ; Align : 0 = à partir de là, 0.5 = centré dessus, 1 = finit là. */
	void Text(const FString& Content, const FVector2D& Position, const FSlateFontInfo& Font, const FLinearColor& Color, float Align = 0.f) const;
	void Rect(const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color) const;
	/** ImageStart et ImageEnd : morceau de l'image à dessiner, de 0 à 1 (à l'envers = image retournée). */
	void Image(UTexture2D* Texture, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color,
		const FVector2D& ImageStart = FVector2D::ZeroVector, const FVector2D& ImageEnd = FVector2D::UnitVector) const;

	/** Grand panneau de verre à coins coupés, avec son trait lumineux. */
	void Panel(const FVector2D& Position, const FVector2D& Size, const FLinearColor& LineColor) const;
	/** Petit cadre de verre (case de compétence, étiquette). */
	void Frame(const FVector2D& Position, const FVector2D& Size, const FLinearColor& FillColor, const FLinearColor& LineColor) const;
	/** Texte dans un petit cadre à sa mesure. Position et Align comme pour Text. */
	void Chip(const FString& Content, const FVector2D& Position, const FLinearColor& Color, float Align = 0.f) const;
	/** Jauge graduée tous les dixièmes ; plus haute que large, elle se remplit de bas en haut. */
	void Gauge(const FVector2D& Position, const FVector2D& Size, float Ratio, const FLinearColor& Color) const;

	/** Police de la charte à une autre taille. */
	static FSlateFontInfo Resize(FSlateFontInfo Font, float Size);

private:
	FSlateFontInfo ToScreen(FSlateFontInfo Font) const;
	/** Image étirée sans déformer ses coins, comme dans les menus. */
	void Box(const FSlateBrush& Brush, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color) const;

	UCanvas& Canvas;
	float Scale = 1.f;
};
