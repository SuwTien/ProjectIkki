#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Onglet Touches : liste des touches du jeu (lue dans UIkkiInputSetup). Modifiables plus tard. */
class PROJECTIKKI_API SIkkiKeysTab : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiKeysTab) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
