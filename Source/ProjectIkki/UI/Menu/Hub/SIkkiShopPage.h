#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Page d'une boutique du hub. Vide pour l'instant : le contenu viendra avec les pièces d'avion. */
class PROJECTIKKI_API SIkkiShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopPage) {}
		SLATE_ATTRIBUTE(FText, ShopName)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
