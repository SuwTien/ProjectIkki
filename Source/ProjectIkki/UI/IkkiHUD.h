#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IkkiHUD.generated.h"

/**
 * HUD provisoire dessiné sur le Canvas : cercle de pilotage, curseur de la souris, vitesse.
 * Sera remplacé par un HUD UMG à l'étape 5.
 */
UCLASS()
class PROJECTIKKI_API AIkkiHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCircle(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments = 48);
	void DrawCross(const FVector2D& Center, float Size, const FLinearColor& Color);
};
