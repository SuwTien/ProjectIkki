#include "UI/IkkiHUD.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/Canvas.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Town/IkkiTownCharacter.h"
#include "UI/IkkiHUDColors.h"

// Formation du joueur : liste des membres et leur vie en haut à droite, nom au-dessus de chacun.

void AIkkiHUD::DrawFormation()
{
	const AIkkiPlayerState* Player = PlayerOwner->GetPlayerState<AIkkiPlayerState>();
	const FIkkiFormation Formation = IkkiFormations::GetFormationOf(Player);
	if (Formation.Members.IsEmpty())
	{
		return;
	}

	constexpr float Width = 220.f;
	const float Left = Canvas->ClipX - Width - 40.f;
	float Top = 40.f;
	DrawText(FString::Printf(TEXT("Formation %d/%d (F)"), Formation.Members.Num(), IkkiFormations::MaxMembers), IkkiHudColors::Green, Left, Top, nullptr, 1.3f);
	Top += 32.f;
	for (const AIkkiPlayerState* Member : Formation.Members)
	{
		FString Name = Member->GetPlayerName();
		const APawn* MemberPawn = Member->GetPawn();
		if (Member != Player && MemberPawn)
		{
			const float LabelHeight = MemberPawn->IsA<AIkkiTownCharacter>() ? 130.f : 450.f;
			DrawWorldLabel(Name, MemberPawn->GetActorLocation() + FVector(0.f, 0.f, LabelHeight), IkkiHudColors::Green, 1.2f);
		}

		if (Member == Formation.GetLeader())
		{
			Name += TEXT(" (chef)");
		}
		DrawText(Name, FLinearColor::White, Left, Top, nullptr, 1.2f);
		Top += 24.f;
		// Pas de vie en ville.
		if (const UIkkiHealthComponent* Health = MemberPawn ? MemberPawn->FindComponentByClass<UIkkiHealthComponent>() : nullptr)
		{
			const float Ratio = FMath::Clamp(Health->GetHealthRatio(), 0.f, 1.f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), Left, Top, Width, 8.f);
			DrawRect(Ratio < 0.3f ? IkkiHudColors::Red : IkkiHudColors::Green, Left, Top, Width * Ratio, 8.f);
			Top += 14.f;
		}
		Top += 4.f;
	}
}
