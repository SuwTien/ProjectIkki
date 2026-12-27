#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Icône commune (objets, compétences, et ce qui viendra) : l'image de la colonne Icone (Data/Icones/<nom>.png),
 * teintée de la couleur de la ligne sur fond sombre (sauf une photo d'avion, déjà en couleurs), avec ses lettres en haut à droite ; sans image, un carré de
 * couleur avec les lettres au centre.
 * Un petit texte en bas (« Lv2 » pour une compétence, « 150 » pour une pile d'objets) et un en haut à gauche
 * (touche de la barre). Tout est relu à chaque image (attributs).
 */
class PROJECTIKKI_API SIkkiIcon : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiIcon) : _PhotoTint(FLinearColor::White), _Size(64.f) {}
		SLATE_ATTRIBUTE(FSlateColor, Color)
		/** Lettres : au centre sans image, en petit en haut à droite sur une image. */
		SLATE_ATTRIBUTE(FText, ShortName)
		/** Nom de l'image dans Data/Icones (sans .png) ; vide = initiales. */
		SLATE_ATTRIBUTE(FName, IconName)
		SLATE_ATTRIBUTE(FText, BottomText)
		SLATE_ATTRIBUTE(FText, TopLeftText)
		/** Teinte d'une photo d'avion (colonne Teinte) ; blanc = couleurs d'origine. */
		SLATE_ARGUMENT(FLinearColor, PhotoTint)
		SLATE_ARGUMENT(float, Size)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	const FSlateBrush* GetImage() const;
	FSlateColor GetImageColor() const;
	bool HasImage() const { return GetImage() != nullptr; }

	TAttribute<FSlateColor> Color;
	TAttribute<FName> IconName;
	FLinearColor PhotoTint = FLinearColor::White;
};
