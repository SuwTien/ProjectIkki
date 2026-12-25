#include "UI/IkkiHUD.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/Canvas.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Skills/IkkiSkillTargetingComponent.h"
#include "Town/IkkiTownCharacter.h"
#include "UI/IkkiHUDColors.h"

// Formation du joueur : une bulle par autre membre à gauche (nom, vie, bouclier), et son nom au-dessus de lui.

namespace
{
	constexpr float FormationCardLeft = 40.f;
	/** Sous les textes d'état du vol. */
	constexpr float FormationCardsTop = 440.f;
	constexpr float FormationCardWidth = 240.f;
	constexpr float FormationCardGap = 6.f;
	constexpr float FormationCardPadding = 8.f;
	constexpr float FormationNameHeight = 20.f;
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
		return FormationNameHeight + Bars + FormationCardPadding * 2.f;
	}
}

void AIkkiHUD::DrawFormation()
{
	const AIkkiPlayerState* Player = PlayerOwner->GetPlayerState<AIkkiPlayerState>();
	const FIkkiFormation Formation = IkkiFormations::GetFormationOf(Player);
	// Pas soi-même : ses propres infos sont déjà dans le HUD (Ced).
	TArray<AIkkiPlayerState*> Others = Formation.Members;
	Others.RemoveAll([Player](const AIkkiPlayerState* Member) { return Member == Player; });
	// Sauf pendant le choix d'une cible, pour pouvoir cliquer sur soi.
	TArray<const AIkkiPlayerState*> Cards;
	if (GetActiveTargeting() && Player)
	{
		Cards.Add(Player);
	}
	Cards.Append(Others);
	if (Cards.IsEmpty())
	{
		return;
	}

	float TotalHeight = 0.f;
	for (const AIkkiPlayerState* Member : Cards)
	{
		TotalHeight += GetFormationCardHeight(FindMemberHealth(*Member)) + FormationCardGap;
	}
	// Petit écran : la liste remonte pour rester entière.
	float Top = FMath::Max(0.f, FMath::Min(FormationCardsTop, Canvas->ClipY - TotalHeight));
	for (const AIkkiPlayerState* Member : Cards)
	{
		const APawn* MemberPawn = Member->GetPawn();
		if (MemberPawn && Member != Player)
		{
			const float LabelHeight = MemberPawn->IsA<AIkkiTownCharacter>() ? 130.f : 450.f;
			DrawWorldLabel(Member->GetPlayerName(), MemberPawn->GetActorLocation() + FVector(0.f, 0.f, LabelHeight), IkkiHudColors::Green, 1.2f);
		}
		Top += DrawFormationCard(*Member, Member == Formation.GetLeader(), Top) + FormationCardGap;
	}
}

float AIkkiHUD::DrawFormationCard(const AIkkiPlayerState& Member, bool bLeader, float Top)
{
	const UIkkiHealthComponent* Health = FindMemberHealth(Member);
	const float Height = GetFormationCardHeight(Health);
	const UIkkiSkillTargetingComponent* Targeting = GetActiveTargeting();
	const bool bClickable = Targeting && Targeting->CanPick(Member.GetPawn());
	if (bClickable)
	{
		const FVector2D Corner(FormationCardLeft, Top);
		ClickablePlayers.Emplace(FBox2D(Corner, Corner + FVector2D(FormationCardWidth, Height)), &Member);
	}
	DrawRect(bClickable ? FLinearColor(0.f, 0.35f, 0.1f, 0.7f) : FLinearColor(0.f, 0.f, 0.f, 0.5f), FormationCardLeft, Top, FormationCardWidth, Height);
	// Trait au bord de la bulle : jaune pour le chef.
	DrawRect(bLeader ? IkkiHudColors::Yellow : IkkiHudColors::Green, FormationCardLeft, Top, 4.f, Height);

	const float Left = FormationCardLeft + FormationCardPadding + 4.f;
	const float Width = FormationCardWidth - FormationCardPadding * 2.f - 4.f;
	float Y = Top + FormationCardPadding;
	DrawText(Member.GetPlayerName() + (bLeader ? TEXT(" (chef)") : TEXT("")), FLinearColor::White, Left, Y, nullptr, 1.1f);
	if (!Health)
	{
		return Height;
	}

	const FString Points = FString::FromInt(FMath::CeilToInt(Health->GetHealth()));
	float PointsWidth = 0.f, PointsHeight = 0.f;
	GetTextSize(Points, PointsWidth, PointsHeight, nullptr, 1.1f);
	DrawText(Points, FLinearColor::White, Left + Width - PointsWidth, Y, nullptr, 1.1f);

	const FLinearColor EmptyBar(1.f, 1.f, 1.f, 0.12f);
	const float HealthRatio = FMath::Clamp(Health->GetHealthRatio(), 0.f, 1.f);
	Y += FormationNameHeight + FormationBarGap;
	DrawRect(EmptyBar, Left, Y, Width, FormationHealthBarHeight);
	DrawRect(HealthRatio < 0.3f ? IkkiHudColors::Red : IkkiHudColors::Green, Left, Y, Width * HealthRatio, FormationHealthBarHeight);

	// Bouclier à la même échelle que la vie : aussi long = autant de points.
	const float ShieldRatio = FMath::Clamp(Health->GetShield() / FMath::Max(1.f, Health->MaxHealth), 0.f, 1.f);
	Y += FormationHealthBarHeight + FormationBarGap;
	DrawRect(EmptyBar, Left, Y, Width, FormationShieldBarHeight);
	DrawRect(IkkiHudColors::Blue, Left, Y, Width * ShieldRatio, FormationShieldBarHeight);
	return Height;
}
