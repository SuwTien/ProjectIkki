#include "UI/IkkiHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Town/IkkiInteractComponent.h"
#include "Town/IkkiShopStand.h"
#include "UI/IkkiHUDColors.h"
#include "World/IkkiWarpPortal.h"
#include "World/IkkiZoneCatalog.h"

// HUD de la ville : touches, nom des portails et des boutiques.

void AIkkiHUD::DrawTown(const APawn& ViewedPawn)
{
	DrawText(IkkiZones::GetDestinationName(IkkiZones::Town), FLinearColor::White, 40.f, 40.f, nullptr, 1.5f);
	DrawText(TEXT("ZQSD : marcher   Shift : courir   Souris : regarder   Clic ou E : ouvrir une boutique   I : \u00E9quipement   K : comp\u00E9tences   F : formation"),
		FLinearColor::White, 40.f, 75.f, nullptr, 1.2f);

	for (TActorIterator<AIkkiWarpPortal> It(GetWorld()); It; ++It)
	{
		DrawWorldLabel(IkkiZones::GetDestinationName(It->GetDestination()),
			It->GetActorLocation() + FVector(0.f, 0.f, It->GetScaledRadius() * 1.3f), IkkiHudColors::Yellow, 1.4f);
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
			bAimed ? IkkiHudColors::Yellow : FLinearColor::White, bAimed ? 1.6f : 1.2f);
	}
}

void AIkkiHUD::DrawWorldLabel(const FString& Text, const FVector& WorldLocation, const FLinearColor& Color, float Scale)
{
	FVector2D OnScreen;
	if (!ProjectIfInFront(WorldLocation, OnScreen))
	{
		return;
	}
	float Width = 0.f, Height = 0.f;
	GetTextSize(Text, Width, Height, nullptr, Scale);
	DrawText(Text, Color, OnScreen.X - Width * 0.5f, OnScreen.Y - Height, nullptr, Scale);
}
