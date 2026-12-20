#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"

/**
 * Charte graphique de toutes les interfaces du jeu : couleurs, polices, tailles.
 * Changer l'apparence des menus = changer ce fichier seulement.
 */
namespace IkkiUiStyle
{
	// Couleurs
	PROJECTIKKI_API FLinearColor Background();   // voile derrière les menus
	PROJECTIKKI_API FLinearColor Panel();        // fond des panneaux
	PROJECTIKKI_API FLinearColor Accent();       // titres, boutons
	PROJECTIKKI_API FLinearColor Text();         // texte courant
	PROJECTIKKI_API FLinearColor TextDim();      // texte secondaire

	// Polices
	PROJECTIKKI_API FSlateFontInfo TitleFont();
	PROJECTIKKI_API FSlateFontInfo ButtonFont();
	PROJECTIKKI_API FSlateFontInfo BodyFont();

	/** Pinceau uni (teinté par la couleur du widget). */
	PROJECTIKKI_API const FSlateBrush* SolidBrush();

	// Tailles, en pixels
	constexpr float ButtonWidth = 320.f;
	constexpr float ButtonHeight = 52.f;
	constexpr float Spacing = 12.f;
	constexpr float PanelPadding = 40.f;
}
