#include "UI/IkkiHUD.h"

#include "Combat/IkkiHealthComponent.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"
#include "Skills/IkkiSkillComponent.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Skills/SIkkiSkillSlot.h"

// Barre de compétences du HUD (touches 1 à 0).

namespace
{
	constexpr float HudSkillSize = 44.f;
	constexpr float HudSkillGap = 6.f;
	constexpr float HudSkillBottomMargin = 24.f;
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

	for (int32 Index = 0; Index < UIkkiSkillBar::SlotCount; ++Index)
	{
		const float X = Left + Index * (HudSkillSize + HudSkillGap);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X - 2.f, Top - 2.f, HudSkillSize + 4.f, HudSkillSize + 4.f);

		const FIkkiSkillDefinition* Skill = Catalog->Find(Bar->GetSlot(Loadout->GetAircraftClass(), Index));
		if (Skill)
		{
			DrawRect(Skill->Color, X, Top, HudSkillSize, HudSkillSize);
			DrawText(SIkkiItemSlot::MakeShortName(Skill->Name).ToString(), FLinearColor::Black, X + 10.f, Top + 14.f, nullptr, 1.1f);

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
				DrawText(FString::Printf(TEXT("%d s"), FMath::CeilToInt(BuffLeft)), FLinearColor::White, X + 8.f, Top - 20.f, nullptr, 1.f);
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
		DrawText(FString::Printf(TEXT("Bouclier %d"), FMath::CeilToInt(Health->GetShield())), IkkiHudColors::Blue, Left, Top - 44.f, nullptr, 1.3f);
	}
}
