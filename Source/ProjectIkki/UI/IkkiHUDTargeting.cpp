#include "UI/IkkiHUD.h"

#include "Core/IkkiPlayerState.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/Canvas.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Skills/IkkiSkillTargetingComponent.h"
#include "UI/IkkiHUDColors.h"

// Choix de la cible d'une compétence : joueurs cliquables à l'écran (les bulles sont dans IkkiHUDFormation.cpp).

namespace
{
	/** Rayon du cercle cliquable autour d'un joueur, en pixels. */
	constexpr float TargetPickRadius = 36.f;
}

const UIkkiSkillTargetingComponent* AIkkiHUD::GetActiveTargeting() const
{
	const UIkkiSkillTargetingComponent* Targeting = PlayerOwner ? PlayerOwner->FindComponentByClass<UIkkiSkillTargetingComponent>() : nullptr;
	return Targeting && Targeting->IsChoosing() ? Targeting : nullptr;
}

const AIkkiPlayerState* AIkkiHUD::FindPlayerAt(const FVector2D& ScreenPosition) const
{
	// Les bulles d'abord : elles sont dessinées par-dessus le monde et ajoutées en premier.
	for (const TPair<FBox2D, TWeakObjectPtr<const AIkkiPlayerState>>& Clickable : ClickablePlayers)
	{
		if (Clickable.Key.IsInside(ScreenPosition))
		{
			return Clickable.Value.Get();
		}
	}
	return nullptr;
}

void AIkkiHUD::DrawSkillTargets(const UIkkiSkillTargetingComponent& Targeting)
{
	const FIkkiSkillDefinition* Skill = Targeting.GetPendingSkill();
	if (!Skill)
	{
		return;
	}
	const FString Help = FString::Printf(TEXT("%s : cliquez sur un joueur, ou la m\u00EAme touche pour vous. \u00C9chap : annuler"), *Skill->Name);
	float Width = 0.f, Height = 0.f;
	GetTextSize(Help, Width, Height, nullptr, 1.6f);
	DrawText(Help, IkkiHudColors::Green, ScreenCenter.X - Width * 0.5f, Canvas->ClipY * 0.72f, nullptr, 1.6f);

	TArray<AIkkiPlayerState*> Players;
	IkkiFormations::GetPlayers(*GetWorld(), Players);
	const AIkkiPlayerState* Own = PlayerOwner->GetPlayerState<AIkkiPlayerState>();
	for (const AIkkiPlayerState* Player : Players)
	{
		const APawn* Pawn = Player->GetPawn();
		FVector2D OnScreen;
		if (Player == Own || !Targeting.CanPick(Pawn) || !ProjectIfInFront(Pawn->GetActorLocation(), OnScreen))
		{
			continue;
		}
		DrawCircle(OnScreen, TargetPickRadius, IkkiHudColors::Green, 32);
		if (!IkkiFormations::AreTogether(Own, Player)) // Les membres ont déjà leur nom.
		{
			DrawWorldLabel(Player->GetPlayerName(), Pawn->GetActorLocation() + FVector(0.f, 0.f, 450.f), IkkiHudColors::Green, 1.2f);
		}
		const FVector2D Half(TargetPickRadius, TargetPickRadius);
		ClickablePlayers.Emplace(FBox2D(OnScreen - Half, OnScreen + Half), Player);
	}
}
