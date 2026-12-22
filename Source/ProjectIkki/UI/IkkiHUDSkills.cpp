#include "UI/IkkiHUD.h"

#include "Combat/IkkiHealthComponent.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillComponent.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiIconLibrary.h"
#include "Engine/Texture2D.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Skills/SIkkiSkillSlot.h"

// Barre de compétences du HUD (touches 1 à 0).

namespace
{
	constexpr float HudSkillSize = 44.f;
	constexpr float HudSkillGap = 6.f;
	constexpr float HudSkillBottomMargin = 24.f;
	/** Jauge de Flux, juste au-dessus de la barre. */
	constexpr float HudFluxHeight = 8.f;
	const FLinearColor HudFluxColor(0.55f, 0.35f, 1.f);
}

void AIkkiHUD::DrawSkillBar(const APawn& ViewedPawn)
{
	const UIkkiLoadoutComponent* Loadout = ViewedPawn.FindComponentByClass<UIkkiLoadoutComponent>();
	const UIkkiSkillComponent* Skills = ViewedPawn.FindComponentByClass<UIkkiSkillComponent>();
	UGameInstance* Instance = PlayerOwner ? PlayerOwner->GetGameInstance() : nullptr;
	UIkkiSkillBar* Bar = Instance ? Instance->GetSubsystem<UIkkiSkillBar>() : nullptr;
	const UIkkiSkillCatalog* Catalog = Instance ? Instance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	if (!Loadout || !Skills || !Bar || !Catalog || !Loadout->GetAircraftClass())
	{
		return;
	}

	const float Width = UIkkiSkillBar::SlotCount * HudSkillSize + (UIkkiSkillBar::SlotCount - 1) * HudSkillGap;
	const float Left = ScreenCenter.X - Width * 0.5f;
	const float Top = Canvas->ClipY - HudSkillBottomMargin - HudSkillSize;

	// Jauge de Flux sur toute la largeur de la barre.
	const UIkkiFluxComponent* FluxGauge = ViewedPawn.FindComponentByClass<UIkkiFluxComponent>();
	if (FluxGauge)
	{
		const float FluxTop = Top - 8.f - HudFluxHeight;
		const float Fill = FMath::Clamp(FluxGauge->GetFlux() / FMath::Max(1.f, FluxGauge->GetMaxFlux()), 0.f, 1.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), Left - 2.f, FluxTop - 2.f, Width + 4.f, HudFluxHeight + 4.f);
		DrawRect(HudFluxColor, Left, FluxTop, Width * Fill, HudFluxHeight);
		DrawText(FString::Printf(TEXT("Flux %d / %d"), FMath::FloorToInt(FluxGauge->GetFlux()), FMath::RoundToInt(FluxGauge->GetMaxFlux())),
			HudFluxColor, Left + Width + 10.f, FluxTop - 6.f, nullptr, 1.f);
	}

	for (int32 Index = 0; Index < UIkkiSkillBar::SlotCount; ++Index)
	{
		const float X = Left + Index * (HudSkillSize + HudSkillGap);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X - 2.f, Top - 2.f, HudSkillSize + 4.f, HudSkillSize + 4.f);

		const FName SlotId = Bar->GetSlot(Loadout->GetAircraftClass(), Index);
		const int32 Rank = Loadout->GetSkillRank(SlotId);
		const FIkkiSkillDefinition* Skill = Catalog->FindRank(SlotId, FMath::Max(1, Rank));
		if (Skill)
		{
			// Même icône que dans les fenêtres : image teintée sur fond sombre, sinon couleur et initiales.
			if (UTexture2D* Image = IkkiIconLibrary::FindTexture(Skill->Icon))
			{
				DrawRect(Skill->Color * FLinearColor(0.22f, 0.22f, 0.22f, 1.f), X, Top, HudSkillSize, HudSkillSize);
				DrawTexture(Image, X + 3.f, Top + 3.f, HudSkillSize - 6.f, HudSkillSize - 6.f, 0.f, 0.f, 1.f, 1.f, Skill->Color);
				// Lettres en haut à droite, par-dessus l'image (comme SIkkiIcon).
				const FString Letters = SIkkiItemSlot::MakeShortName(Skill->Name, Skill->Letters).ToString();
				float LettersWidth = 0.f, LettersHeight = 0.f;
				GetTextSize(Letters, LettersWidth, LettersHeight, nullptr, 0.8f);
				DrawText(Letters, FLinearColor::White, X + HudSkillSize - LettersWidth - 3.f, Top + 1.f, nullptr, 0.8f);
			}
			else
			{
				DrawRect(Skill->Color, X, Top, HudSkillSize, HudSkillSize);
				DrawText(SIkkiItemSlot::MakeShortName(Skill->Name, Skill->Letters).ToString(), FLinearColor::Black, X + 10.f, Top + 14.f, nullptr, 1.1f);
			}

			// Pas achetée : case éteinte.
			if (Rank == 0)
			{
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), X, Top, HudSkillSize, HudSkillSize);
			}
			// Pas assez de Flux : voile violet.
			if (FluxGauge && FluxGauge->GetFlux() < Skill->FluxCost)
			{
				DrawRect(FLinearColor(0.15f, 0.05f, 0.3f, 0.6f), X, Top, HudSkillSize, HudSkillSize);
			}

			// Recharge : un voile sombre qui se retire, et les secondes restantes.
			float Duration = 0.f;
			const float CooldownLeft = Skills->GetCooldownLeft(Skill->Id, Duration);
			if (CooldownLeft > 0.f && Duration > 0.f)
			{
				const float Covered = HudSkillSize * FMath::Clamp(CooldownLeft / Duration, 0.f, 1.f);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), X, Top, HudSkillSize, Covered);
				DrawText(FString::FromInt(FMath::CeilToInt(CooldownLeft)), FLinearColor::White, X + 12.f, Top + 12.f, nullptr, 1.3f);
			}

			// Buff en cours : cadre blanc et temps restant au-dessus.
			const float BuffLeft = Skills->GetBuffTimeLeft(Skill->Id);
			if (BuffLeft > 0.f)
			{
				DrawSquare(FVector2D(X + HudSkillSize * 0.5f, Top + HudSkillSize * 0.5f), HudSkillSize * 0.5f + 3.f, FLinearColor::White);
				DrawText(FString::Printf(TEXT("%d s"), FMath::CeilToInt(BuffLeft)), FLinearColor::White, X + 8.f, Top - 36.f, nullptr, 1.f);
			}
		}
		else
		{
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.06f), X, Top, HudSkillSize, HudSkillSize);
		}
		DrawText(SIkkiSkillSlot::GetKeyText(Index).ToString(), IkkiHudColors::Light, X + 2.f, Top + HudSkillSize - 14.f, nullptr, 0.9f);
	}

	// Bouclier en cours : ses points, au-dessus de la barre.
	const UIkkiHealthComponent* Health = ViewedPawn.FindComponentByClass<UIkkiHealthComponent>();
	if (Health && Health->GetShield() > 0.f)
	{
		DrawText(FString::Printf(TEXT("Bouclier %d"), FMath::CeilToInt(Health->GetShield())), IkkiHudColors::Blue, Left, Top - 62.f, nullptr, 1.3f);
	}
}
