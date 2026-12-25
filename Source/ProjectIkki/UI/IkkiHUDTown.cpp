#include "UI/IkkiHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Town/IkkiInteractComponent.h"
#include "Town/IkkiShopStand.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "World/IkkiWarpPortal.h"
#include "World/IkkiZoneCatalog.h"

// HUD de la ville : touches, nom des portails et des boutiques.

void AIkkiHUD::DrawTown(const APawn& ViewedPawn)
{
	DrawPlacePanel(IkkiZones::GetDestinationName(IkkiZones::Town));
	const FIkkiHudPaint Paint(*Canvas);
	Paint.Chip(TEXT("ZQSD : marcher   Shift : courir   Souris : regarder   Clic ou E : ouvrir une boutique   I : \u00E9quipement   K : comp\u00E9tences   F : formation"),
		FVector2D(Paint.GetScreenWidth() * 0.5f, FIkkiHudPaint::ScreenHeight - FIkkiHudPaint::ScreenMargin - FIkkiHudPaint::ChipHeight), IkkiUiStyle::TextDim(), 0.5f);

	for (TActorIterator<AIkkiWarpPortal> It(GetWorld()); It; ++It)
	{
		DrawWorldLabel(IkkiZones::GetDestinationName(It->GetDestination()),
			It->GetActorLocation() + FVector(0.f, 0.f, It->GetScaledRadius() * 1.3f), IkkiHudColors::Yellow, 18.f);
	}
	DrawShopNames(ViewedPawn);
}

void AIkkiHUD::DrawShopNames(const APawn& ViewedPawn)
{
	const UIkkiInteractComponent* Interact = ViewedPawn.FindComponentByClass<UIkkiInteractComponent>();
	const AIkkiShopStand* Aimed = Interact ? Interact->GetAimedShop() : nullptr;
	const FVector Eye = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	for (TActorIterator<AIkkiShopStand> It(GetWorld()); It; ++It)
	{
		// Pas de nom pour une boutique trop loin, ou vue de derrière son mur.
		const FVector ToEye = Eye - It->GetActorLocation();
		if (ToEye.Size() > ShopNameRange || (It->IsInWall() && FVector::DotProduct(ToEye, It->GetActorForwardVector()) <= 0.f))
		{
			continue;
		}
		const bool bAimed = *It == Aimed;
		const FString& Name = It->GetShop().Name;
		DrawWorldLabel(bAimed ? Name + TEXT("  -  clic : ouvrir") : Name, It->GetLabelLocation(),
			bAimed ? IkkiHudColors::Yellow : FLinearColor::White, bAimed ? 20.f : 16.f);
	}
}

void AIkkiHUD::DrawWorldLabel(const FString& Text, const FVector& WorldLocation, const FLinearColor& Color, float Size)
{
	FVector2D OnScreen;
	if (ProjectIfInFront(WorldLocation, OnScreen))
	{
		DrawNameTag(Text, OnScreen, Color, Size);
	}
}
