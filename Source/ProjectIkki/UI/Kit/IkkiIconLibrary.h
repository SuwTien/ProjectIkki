#pragma once

#include "CoreMinimal.h"

class UTexture2D;
struct FSlateBrush;

/**
 * Images des icônes, lues dans Data/Icones/<nom>.png (blanches sur fond transparent, teintées par le jeu).
 * Le nom vient de la colonne Icone des tableaux (objets, compétences). Chargées une fois, gardées en mémoire.
 * Exception : une image « avion_<nom> » est une photo de l'avion 3D, en couleurs, à ne pas teinter (IsColored).
 * Images : game-icons.net (CC BY 3.0) et les avions du jeu, voir CREDITS.md.
 */
namespace IkkiIconLibrary
{
	/** Charge une image de Data/ (« Icones/turbine.png ») une seule fois et la garde pour toute la partie ; nullptr si elle manque. */
	PROJECTIKKI_API UTexture2D* LoadDataTexture(const FString& RelativePath);

	/** Pinceau Slate de l'icône, ou nullptr si le nom est vide ou l'image absente. */
	PROJECTIKKI_API const FSlateBrush* FindBrush(FName IconName);

	/** La même image en grand (Data/Icones/grands/<nom>.png), pour un affichage pleine page ; à défaut, l'icône. */
	PROJECTIKKI_API const FSlateBrush* FindLargeBrush(FName IconName);

	/** Image déjà en couleurs (« avion_... », faite par Outils/Avions/icones_avions.py) : l'afficher sans la teinter. */
	PROJECTIKKI_API bool IsColored(FName IconName);

	/** Texture de l'icône (HUD), ou nullptr. */
	PROJECTIKKI_API UTexture2D* FindTexture(FName IconName);
}
