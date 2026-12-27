#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"

/**
 * Charte graphique de toutes les interfaces du jeu, style « Hologramme » : verre sombre, traits turquoise lumineux,
 * coins coupés. Changer l'apparence des menus = changer ce fichier et les images de Data/Interface.
 */
namespace IkkiUiStyle
{
	// Couleurs
	PROJECTIKKI_API FLinearColor Background();   // voile derrière les menus
	PROJECTIKKI_API FLinearColor Panel();        // fond des panneaux
	PROJECTIKKI_API FLinearColor Line();         // trait lumineux des panneaux
	PROJECTIKKI_API FLinearColor Card();         // fond d'une carte de liste
	PROJECTIKKI_API FLinearColor CardSelected(); // carte choisie, bouton ordinaire
	PROJECTIKKI_API FLinearColor Accent();       // titres, prix, carte choisie
	PROJECTIKKI_API FLinearColor Action();       // bouton principal d'une page (Acheter, Fabriquer)
	PROJECTIKKI_API FLinearColor ActionText();   // texte du bouton principal
	PROJECTIKKI_API FLinearColor Text();         // texte courant
	PROJECTIKKI_API FLinearColor TextDim();      // texte secondaire
	PROJECTIKKI_API FLinearColor Pilot();        // ce qui vient du pilote (niveau, points)
	PROJECTIKKI_API FLinearColor Gain();         // ce qu'une pièce apporte, stat qui monte
	PROJECTIKKI_API FLinearColor Loss();         // stat qui baisse

	// Polices (Chakra Petch, Data/Interface)
	PROJECTIKKI_API FSlateFontInfo TitleFont();
	PROJECTIKKI_API FSlateFontInfo HeadingFont();
	PROJECTIKKI_API FSlateFontInfo ButtonFont();
	PROJECTIKKI_API FSlateFontInfo BodyFont();
	PROJECTIKKI_API FSlateFontInfo SmallFont();

	/** Pinceau uni (teinté par la couleur du widget). */
	PROJECTIKKI_API const FSlateBrush* SolidBrush();

	// Formes blanches à coins coupés (teintées par la couleur du widget) : fond et trait lumineux.
	PROJECTIKKI_API const FSlateBrush* PanelBrush();
	PROJECTIKKI_API const FSlateBrush* PanelLineBrush();
	PROJECTIKKI_API const FSlateBrush* ButtonBrush();
	PROJECTIKKI_API const FSlateBrush* ButtonLineBrush();

	// Tailles, en pixels
	constexpr float ButtonWidth = 320.f;
	constexpr float ButtonHeight = 52.f;
	constexpr float Spacing = 12.f;
	constexpr float PanelPadding = 40.f;
}
