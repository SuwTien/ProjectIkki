#pragma once

#include "CoreMinimal.h"

class UTexture2D;
struct FSlateBrush;

/**
 * Images des icônes, lues dans Data/Icones/<nom>.png (blanches sur fond transparent, teintées par le jeu).
 * Le nom vient de la colonne Icone des tableaux (objets, compétences). Chargées une fois, gardées en mémoire.
 * Images : game-icons.net (CC BY 3.0, voir CREDITS.md).
 */
namespace IkkiIconLibrary
{
	/** Charge une image de Data/ (« Icones/turbine.png ») une seule fois et la garde pour toute la partie ; nullptr si elle manque. */
	PROJECTIKKI_API UTexture2D* LoadDataTexture(const FString& RelativePath);

	/** Pinceau Slate de l'icône, ou nullptr si le nom est vide ou l'image absente. */
	PROJECTIKKI_API const FSlateBrush* FindBrush(FName IconName);

	/** Texture de l'icône (HUD), ou nullptr. */
	PROJECTIKKI_API UTexture2D* FindTexture(FName IconName);
}
