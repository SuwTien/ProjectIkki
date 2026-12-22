#include "UI/IkkiHUD.h"

#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "UI/IkkiHUDColors.h"
#include "World/IkkiWarpPortal.h"
#include "World/IkkiZoneCatalog.h"

// HUD de la ville : touches et nom des portails.

void AIkkiHUD::DrawTown()
{
	DrawText(IkkiZones::GetDestinationName(IkkiZones::Town), FLinearColor::White, 40.f, 40.f, nullptr, 1.5f);
	DrawText(TEXT("ZQSD : marcher   Souris : regarder   I : \u00E9quipement   K : comp\u00E9tences"), FLinearColor::White, 40.f, 75.f, nullptr, 1.2f);

	for (TActorIterator<AIkkiWarpPortal> It(GetWorld()); It; ++It)
	{
		FVector2D OnScreen;
		if (!ProjectIfInFront(It->GetActorLocation() + FVector(0.f, 0.f, It->GetScaledRadius() * 1.3f), OnScreen))
		{
			continue;
		}
		const FString Name = IkkiZones::GetDestinationName(It->GetDestination());
		float Width = 0.f, Height = 0.f;
		GetTextSize(Name, Width, Height, nullptr, 1.4f);
		DrawText(Name, IkkiHudColors::Yellow, OnScreen.X - Width * 0.5f, OnScreen.Y - Height, nullptr, 1.4f);
	}
}
