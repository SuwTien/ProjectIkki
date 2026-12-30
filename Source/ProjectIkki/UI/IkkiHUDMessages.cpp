#include "UI/IkkiHUD.h"

#include "Engine/Canvas.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiRecoveryComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/IkkiLootReceiverComponent.h"
#include "Mastery/IkkiMasteryXpComponent.h"
#include "Network/IkkiWarpComponent.h"
#include "Progression/IkkiXpReceiverComponent.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiUiStyle.h"

// Messages de passage : butin, expérience, niveau gagné, maîtrise qui monte, voyage du groupe, avion abattu.

namespace
{
	/** Sous le cadran, au-dessus de la formation. */
	constexpr float MessagesTop = 336.f;
	/** Touches pour se poser et décoller, juste au-dessus du boost. */
	constexpr float LandingHintTop = 895.f;
}

void AIkkiHUD::DrawFlightMessages(const APawn& ViewedPawn)
{
	const FIkkiHudPaint Paint(*Canvas);
	const float Middle = Paint.GetScreenWidth() * 0.5f;
	FVector2D Position(FIkkiHudPaint::ScreenMargin, MessagesTop);

	const UIkkiLootReceiverComponent* Receiver = ViewedPawn.FindComponentByClass<UIkkiLootReceiverComponent>();
	const FString LootMessage = Receiver ? Receiver->GetRecentMessage() : FString();
	if (!LootMessage.IsEmpty())
	{
		Paint.Chip(LootMessage, Position, IkkiHudColors::Yellow);
		Position.Y += FIkkiHudPaint::ChipHeight + 6.f;
	}

	// Expérience gagnée ; un niveau gagné s'affiche en grand en haut de l'écran.
	const UIkkiXpReceiverComponent* XpReceiver = ViewedPawn.FindComponentByClass<UIkkiXpReceiverComponent>();
	const FString XpMessage = XpReceiver ? XpReceiver->GetRecentMessage() : FString();
	if (XpReceiver && XpReceiver->IsLevelUpMessage())
	{
		Paint.Text(XpMessage, FVector2D(Middle, 210.f), FIkkiHudPaint::Resize(IkkiUiStyle::TitleFont(), 40.f), IkkiHudColors::Yellow, 0.5f);
	}
	else
	{
		Paint.Chip(XpMessage, Position, IkkiUiStyle::Accent());
		Position.Y += XpMessage.IsEmpty() ? 0.f : FIkkiHudPaint::ChipHeight + 6.f;
	}
	if (const UIkkiMasteryXpComponent* Mastery = ViewedPawn.FindComponentByClass<UIkkiMasteryXpComponent>())
	{
		Paint.Chip(Mastery->GetRecentMessage(), Position, IkkiUiStyle::Pilot());
	}

	if (const UIkkiLandingComponent* Landing = ViewedPawn.FindComponentByClass<UIkkiLandingComponent>())
	{
		Paint.Chip(Landing->GetHint(), FVector2D(Middle, LandingHintTop), IkkiUiStyle::Accent(), 0.5f);
	}

	// Abattu : gros « GAME OVER » bien centré, clin d'œil aux vieux jeux (Ced), et le compte à rebours dessous.
	const UIkkiRecoveryComponent* Recovery = ViewedPawn.FindComponentByClass<UIkkiRecoveryComponent>();
	if (Recovery && Recovery->IsDowned())
	{
		const float Center = FIkkiHudPaint::ScreenHeight * 0.5f;
		Paint.Rect(FVector2D(0.f, Center - 110.f), FVector2D(Paint.GetScreenWidth(), 190.f), IkkiUiStyle::Panel().CopyWithNewOpacity(0.6f));
		Paint.Rect(FVector2D(0.f, Center - 110.f), FVector2D(Paint.GetScreenWidth(), 2.f), IkkiUiStyle::Action());
		Paint.Rect(FVector2D(0.f, Center + 78.f), FVector2D(Paint.GetScreenWidth(), 2.f), IkkiUiStyle::Action());
		Paint.Text(TEXT("GAME OVER"), FVector2D(Middle, Center - 100.f), FIkkiHudPaint::Resize(IkkiUiStyle::TitleFont(), 78.f), IkkiUiStyle::Action(), 0.5f);
		Paint.Text(FString::Printf(TEXT("R\u00E9apparition dans %d s"), FMath::CeilToInt(Recovery->GetRespawnTimeLeft())),
			FVector2D(Middle, Center + 26.f), IkkiUiStyle::HeadingFont(), IkkiUiStyle::Text(), 0.5f);
	}
}

void AIkkiHUD::DrawWarpMessage()
{
	const UIkkiWarpComponent* Warp = PlayerOwner->FindComponentByClass<UIkkiWarpComponent>();
	const FIkkiHudPaint Paint(*Canvas);
	Paint.Chip(Warp ? Warp->GetRecentMessage() : FString(), FVector2D(Paint.GetScreenWidth() * 0.5f, 150.f), IkkiHudColors::Yellow, 0.5f);
}
