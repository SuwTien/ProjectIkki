#pragma once

#include "CoreMinimal.h"
#include "Misc/Attribute.h"

class SWidget;

/** Morceaux communs du bas des pages de boutique (SIkkiItemBrowser) : lignes d'information, prix et bouton d'action. */
namespace IkkiShopWidgets
{
	/** Un prix en toutes lettres : « 2000 crédits ». */
	PROJECTIKKI_API FText MakePrice(int32 Price);

	/** Une ligne d'information : texte à gauche, valeur à droite. */
	PROJECTIKKI_API TSharedRef<SWidget> MakeLine(const FText& Label, const TAttribute<FText>& Value);

	/** Prix à gauche et bouton principal à droite, caché tant que CanAct est faux ; le prix passe en vert si IsOwned (« Possédé »). */
	PROJECTIKKI_API TSharedRef<SWidget> MakeAction(const TAttribute<FText>& Price, const TCHAR* ActionLabel, const FSimpleDelegate& OnAction,
		const TAttribute<bool>& CanAct = true, const TAttribute<bool>& IsOwned = false);
}
