#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Onglet Graphismes : qualité d'ensemble (Bas à Épique) et plein écran ou fenêtre. Réglages du moteur, gardés sur le PC. */
class PROJECTIKKI_API SIkkiGraphicsTab : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiGraphicsTab) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void SetQuality(int32 Level);
	bool IsQuality(int32 Level) const;
	void SetFullscreen(bool bFullscreen);
	bool IsFullscreen(bool bFullscreen) const;
};
