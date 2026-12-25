#include "UI/IkkiHUD.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/Canvas.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Skills/IkkiSkillTargetingComponent.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiUiStyle.h"

// Formation du joueur : une bulle par autre membre à gauche (nom, vie, bouclier). Le nom au-dessus de lui : IkkiHUDNames.cpp.

namespace
{
	/** Sous le panneau du lieu et les messages de butin ; au-dessus du panneau de l'avion. */
	constexpr float FormationCardsTop = 216.f;
	constexpr float FormationCardsBottom = 860.f;
	constexpr float FormationCardWidth = 260.f;
	constexpr float FormationCardGap = 6.f;
	constexpr float FormationCardPadding = 14.f;
	constexpr float FormationNameHeight = 22.f;
	constexpr float FormationHealthBarHeight = 9.f;
	constexpr float FormationShieldBarHeight = 6.f;
	constexpr float FormationBarGap = 3.f;

	/** En ville, pas de vie : la bulle ne contient que le nom. */
	const UIkkiHealthComponent* FindMemberHealth(const AIkkiPlayerState& Member)
	{
		const APawn* Pawn = Member.GetPawn();
		return Pawn ? Pawn->FindComponentByClass<UIkkiHealthComponent>() : nullptr;
	}

	float GetFormationCardHeight(const UIkkiHealthComponent* Health)
	{
		const float Bars = Health ? FormationHealthBarHeight + FormationShieldBarHeight + FormationBarGap * 2.f : 0.f;
		return FormationNameHeight + Bars + 16.f;
	}
}

void AIkkiHUD::DrawFormation()
{
	const AIkkiPlayerState* Player = PlayerOwner->GetPlayerState<AIkkiPlayerState>();
	const FIkkiFormation Formation = IkkiFormations::GetFormationOf(Player);
	// Pas soi-même : ses propres infos sont déjà dans le HUD (Ced).
	TArray<AIkkiPlayerState*> Others = Formation.Members;
	Others.RemoveAll([Player](const AIkkiPlayerState* Member) { return Member == Player; });
	if (Others.IsEmpty())
	{
		return;
	}

	float TotalHeight = 0.f;
	for (const AIkkiPlayerState* Member : Others)
	{
		TotalHeight += GetFormationCardHeight(FindMemberHealth(*Member)) + FormationCardGap;
	}
	// Longue liste : elle remonte pour ne pas passer sur le panneau de l'avion.
	float Top = FMath::Max(0.f, FMath::Min(FormationCardsTop, FormationCardsBottom - TotalHeight));
	for (const AIkkiPlayerState* Member : Others)
	{
		Top += DrawFormationCard(*Member, Member == Formation.GetLeader(), Top) + FormationCardGap;
	}
}

float AIkkiHUD::DrawFormationCard(const AIkkiPlayerState& Member, bool bLeader, float Top)
{
	const UIkkiHealthComponent* Health = FindMemberHealth(Member);
	const float Height = GetFormationCardHeight(Health);
	const FIkkiHudPaint Paint(*Canvas);
	const FVector2D Corner(FIkkiHudPaint::ScreenMargin, Top);
	const FVector2D Size(FormationCardWidth, Height);
	const UIkkiSkillTargetingComponent* Targeting = GetActiveTargeting();
	const bool bClickable = Targeting && Targeting->CanPick(Member.GetPawn());
	if (bClickable)
	{
		// La souris est en vrais pixels.
		ClickablePlayers.Emplace(FBox2D(Corner * Paint.GetScale(), (Corner + Size) * Paint.GetScale()), &Member);
	}
	// Trait jaune pour le chef.
	Paint.Frame(Corner, Size, bClickable ? FLinearColor(0.f, 0.35f, 0.1f, 0.7f) : IkkiUiStyle::Panel().CopyWithNewOpacity(0.6f),
		bLeader ? IkkiHudColors::Yellow : (bClickable ? IkkiHudColors::Green : IkkiUiStyle::Line()));

	const float Left = Corner.X + FormationCardPadding;
	const float Width = FormationCardWidth - FormationCardPadding * 2.f;
	float Y = Top + 7.f;
	Paint.Text(Member.GetPlayerName() + (bLeader ? TEXT(" (chef)") : TEXT("")), FVector2D(Left, Y), IkkiUiStyle::SmallFont(), IkkiUiStyle::Text());
	if (!Health)
	{
		return Height;
	}

	Paint.Text(FString::FromInt(FMath::CeilToInt(Health->GetHealth())), FVector2D(Left + Width, Y), IkkiUiStyle::SmallFont(), IkkiUiStyle::Text(), 1.f);

	const float HealthRatio = FMath::Clamp(Health->GetHealthRatio(), 0.f, 1.f);
	Y += FormationNameHeight + FormationBarGap;
	Paint.Gauge(FVector2D(Left, Y), FVector2D(Width, FormationHealthBarHeight), HealthRatio, HealthRatio < 0.3f ? IkkiHudColors::Red : IkkiUiStyle::Line());

	// Bouclier à la même échelle que la vie : aussi long = autant de points.
	const float ShieldRatio = FMath::Clamp(Health->GetShield() / FMath::Max(1.f, Health->MaxHealth), 0.f, 1.f);
	Y += FormationHealthBarHeight + FormationBarGap;
	Paint.Gauge(FVector2D(Left, Y), FVector2D(Width, FormationShieldBarHeight), ShieldRatio, IkkiHudColors::Blue);
	return Height;
}
